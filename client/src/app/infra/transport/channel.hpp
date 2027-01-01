#pragma once

#include <QString>
#include <grpcpp/grpcpp.h>
#include <memory>

#include "admin/admin.grpc.pb.h"
#include "auth/auth.grpc.pb.h"
#include "jobs/jobs.grpc.pb.h"
#include "logs/logs.grpc.pb.h"
#include "printer/printer.grpc.pb.h"
#include "usb/usb.grpc.pb.h"

namespace printedge::core::grpcclient {

class GrpcChannel {
public:
    void connectTo(const QString& host, quint16 port);
    void setSession(const QString& token, bool isAdmin);
    void attachAuth(::grpc::ClientContext& ctx) const;

    QString host() const { return host_; }
    quint16 port() const { return port_; }
    QString token() const { return token_; }
    bool isLoggedIn() const { return !token_.isEmpty(); }
    bool isAdmin() const { return isAdmin_; }

    printedge::auth::AuthService::Stub* authStub() const { return authStub_.get(); }
    printedge::printer::PrinterService::Stub* printerStub() const { return printerStub_.get(); }
    printedge::usb::UsbService::Stub* usbStub() const { return usbStub_.get(); }
    printedge::admin::AdminService::Stub* adminStub() const { return adminStub_.get(); }
    printedge::jobs::JobService::Stub* jobStub() const { return jobStub_.get(); }
    printedge::logs::LogService::Stub* logStub() const { return logStub_.get(); }

private:
    QString host_;
    quint16 port_ = 50051;
    QString token_;
    bool isAdmin_ = false;

    std::shared_ptr<::grpc::Channel> channel_;
    std::unique_ptr<printedge::auth::AuthService::Stub> authStub_;
    std::unique_ptr<printedge::printer::PrinterService::Stub> printerStub_;
    std::unique_ptr<printedge::usb::UsbService::Stub> usbStub_;
    std::unique_ptr<printedge::admin::AdminService::Stub> adminStub_;
    std::unique_ptr<printedge::jobs::JobService::Stub> jobStub_;
    std::unique_ptr<printedge::logs::LogService::Stub> logStub_;
};

} // namespace printedge::core::grpcclient
