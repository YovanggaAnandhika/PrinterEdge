#include "app/services/printer/repositories.hpp"
#include <chrono>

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
        while (watching_) {
            watchCtx_ = std::make_unique<::grpc::ClientContext>();
            channel_->attachAuth(*watchCtx_);

            printedge::printer::WatchRequest req;
            auto reader = stub->WatchStream(watchCtx_.get(), req);

            bool firstEvent = true;
            printedge::printer::PrinterEvent ev;
            while (watching_ && reader->Read(&ev)) {
                if (firstEvent) {
                    firstEvent = false;
                    emit streamConnected();
                }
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
            if (!watching_) break;
            if (!st.ok()) {
                emit streamError(QString::fromStdString(st.error_message()));
            }
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    });
}

bool PrinterRepository::listPdfOutputs(QVector<PdfOutputItem>& out, QString& errorOut) {
    out.clear();
    auto* stub = channel_->printerStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);
    printedge::printer::ListPdfOutputsRequest req;
    printedge::printer::ListPdfOutputsResponse resp;
    const auto st = stub->ListPdfOutputs(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    for (const auto& f : resp.files()) {
        out.append({QString::fromStdString(f.filename()), f.size_bytes(), f.modified_unix()});
    }
    return true;
}

bool PrinterRepository::downloadPdf(const QString& filename, QByteArray& dataOut, QString& errorOut) {
    auto* stub = channel_->printerStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);
    printedge::printer::DownloadPdfRequest req;
    req.set_filename(filename.toStdString());
    printedge::printer::DownloadPdfResponse resp;
    const auto st = stub->DownloadPdf(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    dataOut = QByteArray(resp.data().data(), static_cast<int>(resp.data().size()));
    return true;
}

bool PrinterRepository::getHardwareStatus(const QString& printerId, HardwareStatusItem& out, QString& errorOut) {
    auto* stub = channel_->printerStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);
    printedge::printer::HardwareStatusRequest req;
    req.set_printer_id(printerId.toStdString());
    printedge::printer::HardwareStatusResponse resp;
    const auto st = stub->GetHardwareStatus(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    out.online = resp.online();
    out.paperOut = resp.paper_out();
    out.error = resp.error();
    out.summary = QString::fromStdString(resp.summary());
    return true;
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
    item.ieee1284Id = QString::fromStdString(p.ieee1284_id());
    for (const auto& proto : p.protocols()) {
        item.protocols.append(QString::fromStdString(proto));
    }
    return item;
}

} // namespace printedge::services::printer
