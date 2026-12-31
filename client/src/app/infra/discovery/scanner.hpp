#pragma once

#include <QHash>
#include <QHostAddress>
#include <QObject>
#include <QTimer>
#include <QUdpSocket>

namespace printedge::core::scan {

struct DiscoveredServer {
    QString name;
    QString host;
    quint16 port = 50051;
    int printerCount = 0;
    bool online = true;
};

class Scanner : public QObject {
    Q_OBJECT

public:
    explicit Scanner(QObject* parent = nullptr);
    void start();
    void scanNow();

signals:
    void serverDiscovered(const DiscoveredServer& server);
    void serverLost(const QString& name, quint16 port);

private slots:
    void onReadyRead();

private:
    void parsePacket(const QByteArray& data, const QHostAddress& sender);
    static QByteArray buildPtrQuery(const QString& serviceName);
    static QString readDnsName(const QByteArray& pkt, int& offset);

    QUdpSocket* socket_ = nullptr;
    QTimer* timer_ = nullptr;
    QHash<QString, qint64> lastSeenMs_;
};

} // namespace printedge::core::scan
