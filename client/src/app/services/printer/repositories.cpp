#include "app/services/printer/repositories.hpp"

namespace printedge::services::printer {

PrinterRepository::PrinterRepository(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), channel_(channel) {}

PrinterRepository::~PrinterRepository() {
    stopWatchStream();
}

void PrinterRepository::startWatchStream() {
    stopWatchStream();
    auto* stub = channel_->printerStub();
    if (!stub || !channel_->isLoggedIn()) return;

    watching_ = true;
    watchThread_ = std::thread([this, stub]() {
        watchCtx_ = std::make_unique<::grpc::ClientContext>();
        channel_->attachAuth(*watchCtx_);

        printedge::printer::WatchRequest req;
        auto reader = stub->WatchStream(watchCtx_.get(), req);

        printedge::printer::PrinterEvent ev;
        while (watching_ && reader->Read(&ev)) {
            if (!ev.has_printer()) continue;
            const PrinterItem item = fromProto(ev.printer());

            if (ev.kind() == printedge::printer::EVENT_KIND_CONNECTED) {
                emit printerConnected(item);
            } else if (ev.kind() == printedge::printer::EVENT_KIND_DISCONNECTED) {
                emit printerDisconnected(item.id);
            } else if (ev.kind() == printedge::printer::EVENT_KIND_UPDATED) {
                emit printerUpdated(item);
            }
        }

        const auto st = reader->Finish();
        if (watching_ && !st.ok()) {
            emit streamError(QString::fromStdString(st.error_message()));
        }
        watching_ = false;
    });
}

void PrinterRepository::stopWatchStream() {
    watching_ = false;
    if (watchCtx_) watchCtx_->TryCancel();
    if (watchThread_.joinable()) watchThread_.join();
    watchCtx_.reset();
}

PrinterItem PrinterRepository::fromProto(const printedge::printer::PrinterInfo& p) {
    PrinterItem item;
    item.id = QString::fromStdString(p.id());
    item.vendorId = p.vendor_id();
    item.productId = p.product_id();
    item.serial = QString::fromStdString(p.serial());
    item.manufacturer = QString::fromStdString(p.manufacturer());
    item.product = QString::fromStdString(p.product());
    item.alias = QString::fromStdString(p.alias());
    item.busId = QString::fromStdString(p.bus_id());
    item.isVirtualUsb = (p.mode() != printedge::printer::PRINTER_MODE_NETWORK);
    item.locked = p.locked();
    item.lockedBy = QString::fromStdString(p.locked_by());
    item.rawPort = p.raw_port();
    return item;
}

} // namespace printedge::services::printer
