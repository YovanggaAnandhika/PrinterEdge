#include "app/infra/transport/channel.hpp"

namespace printedge::core::grpcclient {

void GrpcChannel::connectTo(const QString& host, quint16 port) {
    host_ = host;
    port_ = port;
    token_.clear();
    isAdmin_ = false;

    const std::string target = QStringLiteral("%1:%2").arg(host).arg(port).toStdString();
    channel_ = ::grpc::CreateChannel(target, ::grpc::InsecureChannelCredentials());
    authStub_ = printedge::auth::AuthService::NewStub(channel_);
    printerStub_ = printedge::printer::PrinterService::NewStub(channel_);
    usbStub_ = printedge::usb::UsbService::NewStub(channel_);
    adminStub_ = printedge::admin::AdminService::NewStub(channel_);
    jobStub_ = printedge::jobs::JobService::NewStub(channel_);
    logStub_ = printedge::logs::LogService::NewStub(channel_);
}

void GrpcChannel::setSession(const QString& token, bool isAdmin) {
    token_ = token;
    isAdmin_ = isAdmin;
}

void GrpcChannel::attachAuth(::grpc::ClientContext& ctx) const {
    if (!token_.isEmpty()) {
        ctx.AddMetadata("authorization", "Bearer " + token_.toStdString());
    }
}

} // namespace printedge::core::grpcclient
