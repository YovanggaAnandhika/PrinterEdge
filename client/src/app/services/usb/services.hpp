#pragma once

#include <QHash>
#include <QObject>
#include "app/infra/device/tunnel.hpp"
#include "app/services/usb/repositories.hpp"

namespace printedge::services::usb {

class UsbService : public QObject {
    Q_OBJECT

public:
    UsbService(core::grpcclient::GrpcChannel* channel, QObject* parent = nullptr);

    bool attachVirtualUsb(const QString& printerId, const QString& clientName, QString& busIdOut, QString& errorOut);
    bool detachVirtualUsb(const QString& printerId, QString& errorOut);

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
    UsbRepository repo_;
    core::link::UsbTunnelBridge tunnel_;
    QHash<QString, QString> attachedBusIds_;
};

} // namespace printedge::services::usb
