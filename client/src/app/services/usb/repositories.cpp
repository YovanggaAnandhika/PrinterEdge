#include "app/services/usb/repositories.hpp"

namespace printedge::services::usb {

UsbRepository::UsbRepository(core::grpcclient::GrpcChannel* channel) : channel_(channel) {}

bool UsbRepository::attachRemote(const QString& printerId, const QString& clientName, AttachResult& out, QString& errorOut) {
    auto* stub = channel_->usbStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::usb::AttachRequest req;
    req.set_printer_id(printerId.toStdString());
    req.set_client_name(clientName.toStdString());

    printedge::usb::AttachResponse resp;
    const auto st = stub->Attach(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    if (!resp.ok()) {
        errorOut = QString::fromStdString(resp.message());
        return false;
    }
    out.busId = QString::fromStdString(resp.bus_id());
    out.usbipPort = resp.usbip_port();
    out.leaseSeconds = resp.lease_seconds();
    return true;
}

bool UsbRepository::detachRemote(const QString& printerId, QString& errorOut) {
    auto* stub = channel_->usbStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::usb::DetachRequest req;
    req.set_printer_id(printerId.toStdString());

    printedge::usb::DetachResponse resp;
    const auto st = stub->Detach(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    return resp.ok();
}

} // namespace printedge::services::usb
