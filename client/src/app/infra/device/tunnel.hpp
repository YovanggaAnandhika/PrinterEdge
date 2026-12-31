#pragma once

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include "app/infra/transport/channel.hpp"

namespace printedge::core::link {

class UsbTunnelBridge : public QObject {
    Q_OBJECT

public:
    explicit UsbTunnelBridge(QObject* parent = nullptr);
    ~UsbTunnelBridge() override;

    bool start(core::grpcclient::GrpcChannel* channel, const QString& printerId, QString& errorOut);
    void stop();
    bool isRunning() const { return server_->isListening(); }

private slots:
    void onNewConnection();
    void onKeepalive();

private:
    struct Session {
        QTcpSocket* socket = nullptr;
        std::unique_ptr<::grpc::ClientContext> ctx;
        std::unique_ptr<::grpc::ClientReaderWriter<printedge::usb::UsbPacket, printedge::usb::UsbPacket>> stream;
        std::atomic<bool> active{true};
        std::thread readerThread;
    };

    void closeSession(Session* session);

    core::grpcclient::GrpcChannel* channel_ = nullptr;
    QString printerId_;
    QTcpServer* server_ = nullptr;
    QTimer* keepaliveTimer_ = nullptr;
    std::vector<std::unique_ptr<Session>> sessions_;
};

} // namespace printedge::core::link
