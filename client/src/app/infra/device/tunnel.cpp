#include "app/infra/device/tunnel.hpp"

#include <QHostAddress>
#include <QMetaObject>

namespace printedge::core::link {

UsbTunnelBridge::UsbTunnelBridge(QObject* parent)
    : QObject(parent), server_(new QTcpServer(this)), keepaliveTimer_(new QTimer(this)) {
    connect(server_, &QTcpServer::newConnection, this, &UsbTunnelBridge::onNewConnection);
    connect(keepaliveTimer_, &QTimer::timeout, this, &UsbTunnelBridge::onKeepalive);
}

UsbTunnelBridge::~UsbTunnelBridge() {
    stop();
}

bool UsbTunnelBridge::start(core::grpcclient::GrpcChannel* channel, const QString& printerId, QString& errorOut) {
    channel_ = channel;
    printerId_ = printerId;
    if (!keepaliveTimer_->isActive()) {
        keepaliveTimer_->start(20000);
    }
    if (server_->isListening()) {
        return true;
    }
    if (!server_->listen(QHostAddress::LocalHost, 3240)) {
        errorOut = QStringLiteral("Failed to bind local USB/IP bridge 127.0.0.1:3240: %1")
                       .arg(server_->errorString());
        return false;
    }
    return true;
}

void UsbTunnelBridge::stop() {
    keepaliveTimer_->stop();
    if (server_->isListening()) {
        server_->close();
    }
    for (auto& s : sessions_) {
        closeSession(s.get());
    }
    sessions_.clear();
}

void UsbTunnelBridge::onKeepalive() {
    for (auto& s : sessions_) {
        if (!s->active || !s->stream) continue;
        printedge::usb::UsbPacket pkt;
        pkt.set_printer_id(printerId_.toStdString());
        pkt.set_keepalive(true);
        if (!s->stream->Write(pkt)) {
            s->active = false;
        }
    }
}

void UsbTunnelBridge::onNewConnection() {
    while (server_->hasPendingConnections()) {
        QTcpSocket* sock = server_->nextPendingConnection();
        if (!sock || !channel_ || !channel_->usbStub()) {
            if (sock) sock->deleteLater();
            continue;
        }
        sock->setSocketOption(QAbstractSocket::LowDelayOption, 1);

        auto session = std::make_unique<Session>();
        session->socket = sock;
        session->ctx = std::make_unique<::grpc::ClientContext>();
        channel_->attachAuth(*session->ctx);
        session->stream = channel_->usbStub()->TunnelStream(session->ctx.get());

        if (!session->stream) {
            sock->close();
            sock->deleteLater();
            continue;
        }

        Session* rawSession = session.get();

        connect(sock, &QTcpSocket::readyRead, this, [this, rawSession]() {
            if (!rawSession->active || !rawSession->stream) return;
            const QByteArray bytes = rawSession->socket->readAll();
            if (bytes.isEmpty()) return;

            printedge::usb::UsbPacket pkt;
            pkt.set_printer_id(printerId_.toStdString());
            pkt.set_payload(bytes.constData(), static_cast<size_t>(bytes.size()));
            if (!rawSession->stream->Write(pkt)) {
                rawSession->active = false;
            }
        });

        connect(sock, &QTcpSocket::disconnected, this, [this, rawSession]() {
            closeSession(rawSession);
        });

        rawSession->readerThread = std::thread([rawSession]() {
            printedge::usb::UsbPacket pkt;
            while (rawSession->active && rawSession->stream && rawSession->stream->Read(&pkt)) {
                if (!pkt.payload().empty()) {
                    const QByteArray data(pkt.payload().data(), static_cast<int>(pkt.payload().size()));
                    QMetaObject::invokeMethod(
                        rawSession->socket,
                        [sock = rawSession->socket, data]() {
                            if (sock && sock->state() == QAbstractSocket::ConnectedState) {
                                sock->write(data);
                            }
                        },
                        Qt::QueuedConnection);
                }
            }
            rawSession->active = false;
            QMetaObject::invokeMethod(
                rawSession->socket,
                [sock = rawSession->socket]() {
                    if (sock) sock->close();
                },
                Qt::QueuedConnection);
        });

        sessions_.push_back(std::move(session));
    }
}

void UsbTunnelBridge::closeSession(Session* session) {
    if (!session) return;
    const bool wasActive = session->active.exchange(false);
    if (session->ctx) {
        session->ctx->TryCancel();
    }
    if (wasActive && session->stream) {
        session->stream->WritesDone();
    }
    if (session->readerThread.joinable()) {
        session->readerThread.join();
    }
    if (session->socket) {
        session->socket->close();
        session->socket->deleteLater();
        session->socket = nullptr;
    }
}

} // namespace printedge::core::link
