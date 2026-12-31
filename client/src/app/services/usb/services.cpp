#include "app/services/usb/services.hpp"
#include "app/infra/device/vusb.hpp"

namespace printedge::services::usb {

UsbService::UsbService(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), channel_(channel), repo_(channel), tunnel_(this) {}

bool UsbService::attachVirtualUsb(const QString& printerId, const QString& clientName, QString& busIdOut, QString& errorOut) {
    AttachResult res;
    if (!repo_.attachRemote(printerId, clientName, res, errorOut)) {
        return false;
    }
    busIdOut = res.busId;
    attachedBusIds_[printerId] = res.busId;
    if (!tunnel_.start(channel_, printerId, errorOut)) {
        return false;
    }
    return core::link::VirtualUsb::attach(QStringLiteral("127.0.0.1"), res.busId, errorOut);
}

bool UsbService::detachVirtualUsb(const QString& printerId, QString& errorOut) {
    const QString busId = attachedBusIds_.take(printerId);
    QString port;
    if (core::link::VirtualUsb::findAttachedPort(busId, port)) {
        QString osErr;
        core::link::VirtualUsb::detach(port, osErr);
    }
    tunnel_.stop();
    return repo_.detachRemote(printerId, errorOut);
}

} // namespace printedge::services::usb
