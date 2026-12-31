#pragma once

#include "app/infra/transport/channel.hpp"
#include "app/services/usb/model.hpp"

namespace printedge::services::usb {

class UsbRepository {
public:
    explicit UsbRepository(core::grpcclient::GrpcChannel* channel);

    bool attachRemote(const QString& printerId, const QString& clientName, AttachResult& out, QString& errorOut);
    bool detachRemote(const QString& printerId, QString& errorOut);

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
};

} // namespace printedge::services::usb
