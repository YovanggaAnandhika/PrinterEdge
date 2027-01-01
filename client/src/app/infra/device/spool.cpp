#include "app/infra/device/spool.hpp"

#include <QHostAddress>
#include <QMetaObject>
#include <QPointer>
#include <thread>

#ifndef Q_OS_WIN
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace printedge::core::link {

SpoolBridge::SpoolBridge(QObject* parent) : QObject(parent) {}

SpoolBridge::~SpoolBridge() {
    stopAll();
}

bool SpoolBridge::startPort(core::grpcclient::GrpcChannel* channel,
                            const QString& printerId,
                            quint16 localPort,
                            QString& errorOut) {
    channel_ = channel;
    if (servers_.contains(localPort)) {
        return true;
    }

    auto* server = new QTcpServer(this);
    bool listening = server->listen(QHostAddress::LocalHost, localPort);
#ifndef Q_OS_WIN
    if (!listening && server->serverError() == QAbstractSocket::AddressInUseError) {
        const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
        if (fd >= 0) {
            const int yes = 1;
            ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#ifdef SO_REUSEPORT
            ::setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &yes, sizeof(yes));
#endif
            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons(localPort);
            addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0 && ::listen(fd, 16) == 0) {
                listening = server->setSocketDescriptor(fd);
            }
            if (!listening) {
                ::close(fd);
            }
        }
    }
#endif
    if (!listening) {
        errorOut = QStringLiteral("Gagal membuka port lokal %1: %2").arg(localPort).arg(server->errorString());
        server->deleteLater();
        return false;
    }

    connect(server, &QTcpServer::newConnection, this, [this, server, printerId]() {
        while (server->hasPendingConnections()) {
            QTcpSocket* sock = server->nextPendingConnection();
            if (!sock || !channel_ || !channel_->printerStub()) {
                if (sock) sock->deleteLater();
                continue;
            }

            auto ctx = std::make_shared<::grpc::ClientContext>();
            channel_->attachAuth(*ctx);
            auto stream = std::shared_ptr<::grpc::ClientReaderWriter<printedge::printer::PrintChunk, printedge::printer::PrintStatus>>(
                channel_->printerStub()->PrintStream(ctx.get()).release());

            if (!stream) {
                sock->close();
                sock->deleteLater();
                continue;
            }

            auto finalized = std::make_shared<bool>(false);
            QPointer<QTcpSocket> safeSock(sock);
            QPointer<SpoolBridge> self(this);
            auto finalizeStream = [safeSock, self, stream, ctx, printerId, finalized]() {
                if (*finalized) return;
                *finalized = true;

                if (safeSock) {
                    const QByteArray tail = safeSock->readAll();
                    if (!tail.isEmpty()) {
                        printedge::printer::PrintChunk chunk;
                        chunk.set_printer_id(printerId.toStdString());
                        chunk.set_data(tail.constData(), static_cast<size_t>(tail.size()));
                        chunk.set_eof(false);
                        stream->Write(chunk);
                    }
                }

                printedge::printer::PrintChunk eof;
                eof.set_printer_id(printerId.toStdString());
                eof.set_eof(true);
                stream->Write(eof);
                stream->WritesDone();

                std::thread([safeSock, self, stream, ctx]() {
                    printedge::printer::PrintStatus st;
                    while (stream->Read(&st)) {
                        if (!st.device_reply().empty() && self) {
                            const QByteArray reply(st.device_reply().data(),
                                                   static_cast<int>(st.device_reply().size()));
                            QMetaObject::invokeMethod(self.data(), [safeSock, reply]() {
                                if (safeSock && safeSock->isOpen()) {
                                    safeSock->write(reply);
                                }
                            }, Qt::QueuedConnection);
                        }
                    }
                    stream->Finish();
                    if (self) {
                        QMetaObject::invokeMethod(self.data(), [safeSock]() {
                            if (safeSock) {
                                safeSock->disconnectFromHost();
                                safeSock->close();
                            }
                        }, Qt::QueuedConnection);
                    }
                }).detach();
            };

            connect(sock, &QTcpSocket::readyRead, this, [sock, stream, printerId, finalized]() {
                if (*finalized) return;
                const QByteArray data = sock->readAll();
                if (data.isEmpty()) return;
                printedge::printer::PrintChunk chunk;
                chunk.set_printer_id(printerId.toStdString());
                chunk.set_data(data.constData(), static_cast<size_t>(data.size()));
                chunk.set_eof(false);
                stream->Write(chunk);
            });

            connect(sock, &QTcpSocket::readChannelFinished, this, finalizeStream);
            connect(sock, &QTcpSocket::disconnected, this, [sock, finalizeStream]() {
                finalizeStream();
                sock->deleteLater();
            });
        }
    });

    servers_.insert(localPort, server);
    return true;
}

void SpoolBridge::stopPort(quint16 localPort) {
    if (auto* srv = servers_.take(localPort)) {
        srv->close();
        srv->deleteLater();
    }
}

void SpoolBridge::stopAll() {
    for (auto* srv : servers_) {
        srv->close();
        srv->deleteLater();
    }
    servers_.clear();
}

bool SpoolBridge::sendTestPrint(core::grpcclient::GrpcChannel* channel,
                                const QString& printerId,
                                QString& errorOut) {
    if (!channel || !channel->printerStub()) {
        errorOut = QStringLiteral("Tidak terhubung ke server.");
        return false;
    }

    ::grpc::ClientContext ctx;
    channel->attachAuth(ctx);
    auto stream = channel->printerStub()->PrintStream(&ctx);
    if (!stream) {
        errorOut = QStringLiteral("Gagal membuka PrintStream.");
        return false;
    }

    const QByteArray payload("PrintEdge Test Print\r\n--------------------\r\nStatus: OK\r\n\r\n\f");
    printedge::printer::PrintChunk chunk;
    chunk.set_printer_id(printerId.toStdString());
    chunk.set_data(payload.constData(), static_cast<size_t>(payload.size()));
    chunk.set_eof(true);

    stream->Write(chunk);
    stream->WritesDone();

    printedge::printer::PrintStatus st;
    while (stream->Read(&st)) {
        if (!st.error().empty()) {
            errorOut = QString::fromStdString(st.error());
            stream->Finish();
            return false;
        }
    }

    const auto grpcSt = stream->Finish();
    if (!grpcSt.ok()) {
        errorOut = QString::fromStdString(grpcSt.error_message());
        return false;
    }
    return true;
}

} // namespace printedge::core::link
