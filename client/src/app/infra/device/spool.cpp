#include "app/infra/device/spool.hpp"

#include <QHostAddress>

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
    if (!server->listen(QHostAddress::LocalHost, localPort)) {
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

            connect(sock, &QTcpSocket::readyRead, this, [sock, stream, printerId]() {
                const QByteArray data = sock->readAll();
                if (data.isEmpty()) return;
                printedge::printer::PrintChunk chunk;
                chunk.set_printer_id(printerId.toStdString());
                chunk.set_data(data.constData(), static_cast<size_t>(data.size()));
                chunk.set_eof(false);
                stream->Write(chunk);
            });

            connect(sock, &QTcpSocket::disconnected, this, [sock, stream, ctx, printerId]() {
                printedge::printer::PrintChunk eof;
                eof.set_printer_id(printerId.toStdString());
                eof.set_eof(true);
                stream->Write(eof);
                stream->WritesDone();
                stream->Finish();
                sock->deleteLater();
            });
        }
    });

    servers_.insert(localPort, server);
    return true;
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
