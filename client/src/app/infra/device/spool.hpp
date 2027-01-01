#pragma once

#include <QHash>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>

#include "app/infra/transport/channel.hpp"

namespace printedge::core::link {

class SpoolBridge : public QObject {
    Q_OBJECT

public:
    explicit SpoolBridge(QObject* parent = nullptr);
    ~SpoolBridge() override;

    bool startPort(core::grpcclient::GrpcChannel* channel,
                   const QString& printerId,
                   quint16 localPort,
                   QString& errorOut);
    void stopPort(quint16 localPort);
    void stopAll();

    static bool sendTestPrint(core::grpcclient::GrpcChannel* channel,
                              const QString& printerId,
                              QString& errorOut);

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
    QHash<quint16, QTcpServer*> servers_;
};

} // namespace printedge::core::link
