#include "app/infra/discovery/scanner.hpp"

#include <QDataStream>
#include <QDateTime>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QtEndian>

namespace printedge::core::scan {

namespace {
constexpr quint16 kMdnsPort = 5353;
const QHostAddress kMdnsAddr(QStringLiteral("224.0.0.251"));
const QString kServiceType = QStringLiteral("_printedge._tcp.local");
} // namespace

Scanner::Scanner(QObject* parent)
    : QObject(parent), socket_(new QUdpSocket(this)), timer_(new QTimer(this)) {
    connect(socket_, &QUdpSocket::readyRead, this, &Scanner::onReadyRead);
    connect(timer_, &QTimer::timeout, this, &Scanner::scanNow);
}

void Scanner::start() {
    if (socket_->state() != QAbstractSocket::BoundState) {
        if (socket_->bind(QHostAddress::AnyIPv4, kMdnsPort,
                          QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
            for (const auto& iface : QNetworkInterface::allInterfaces()) {
                if (iface.flags().testFlag(QNetworkInterface::CanMulticast) &&
                    iface.flags().testFlag(QNetworkInterface::IsUp)) {
                    socket_->joinMulticastGroup(kMdnsAddr, iface);
                }
            }
        } else {
            socket_->bind(QHostAddress::AnyIPv4, 0);
        }
    }
    scanNow();
    timer_->start(2500);
}

void Scanner::scanNow() {
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    for (auto it = lastSeenMs_.begin(); it != lastSeenMs_.end();) {
        if (nowMs - it.value() > 6000) {
            const QString key = it.key();
            const QString name = key.section(':', 0, -2);
            const quint16 port = key.section(':', -1).toUShort();
            it = lastSeenMs_.erase(it);
            emit serverLost(name, port);
        } else {
            ++it;
        }
    }
    socket_->writeDatagram(buildPtrQuery(kServiceType), kMdnsAddr, kMdnsPort);
}

void Scanner::onReadyRead() {
    while (socket_->hasPendingDatagrams()) {
        const QNetworkDatagram dg = socket_->receiveDatagram();
        parsePacket(dg.data(), dg.senderAddress());
    }
}

QByteArray Scanner::buildPtrQuery(const QString& serviceName) {
    QByteArray pkt;
    QDataStream out(&pkt, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::BigEndian);
    out << quint16(0) << quint16(0) << quint16(1) << quint16(0) << quint16(0) << quint16(0);

    for (const QString& label : serviceName.split('.')) {
        const QByteArray utf8 = label.toUtf8();
        pkt.append(static_cast<char>(utf8.size()));
        pkt.append(utf8);
    }
    pkt.append('\0');
    QDataStream tail(&pkt, QIODevice::Append);
    tail.setByteOrder(QDataStream::BigEndian);
    tail << quint16(12) << quint16(0x8001); // PTR, IN + QU (unicast response)
    return pkt;
}

QString Scanner::readDnsName(const QByteArray& pkt, int& offset) {
    QStringList parts;
    int jumped = -1;
    int guard = 0;

    while (offset < pkt.size() && guard++ < 64) {
        const auto len = static_cast<quint8>(pkt[offset]);
        if (len == 0) {
            offset += 1;
            break;
        }
        if ((len & 0xC0) == 0xC0) {
            if (offset + 1 >= pkt.size()) break;
            const int ptr = ((len & 0x3F) << 8) | static_cast<quint8>(pkt[offset + 1]);
            if (jumped < 0) jumped = offset + 2;
            offset = ptr;
            continue;
        }
        offset += 1;
        if (offset + len > pkt.size()) break;
        parts.append(QString::fromUtf8(pkt.mid(offset, len)));
        offset += len;
    }

    if (jumped >= 0) offset = jumped;
    return parts.join('.');
}

void Scanner::parsePacket(const QByteArray& data, const QHostAddress& sender) {
    if (data.size() < 12) return;
    const auto flags = qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData() + 2));
    if ((flags & 0x8000) == 0) return;

    const quint16 qdCount = qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData() + 4));
    const quint16 anCount = qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData() + 6));
    const quint16 nsCount = qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData() + 8));
    const quint16 arCount = qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData() + 10));

    int offset = 12;
    for (quint16 i = 0; i < qdCount && offset < data.size(); ++i) {
        readDnsName(data, offset);
        offset += 4;
    }

    DiscoveredServer found;
    found.host = sender.toString();
    bool matchedService = false;
    bool isGoodbye = false;

    const int totalRr = anCount + nsCount + arCount;
    for (int i = 0; i < totalRr && offset + 10 <= data.size(); ++i) {
        const QString name = readDnsName(data, offset);
        if (offset + 10 > data.size()) break;

        const quint16 rrType = qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData() + offset));
        const quint32 rrTtl = qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(data.constData() + offset + 4));
        const quint16 rdLen = qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData() + offset + 8));
        offset += 10;
        if (offset + rdLen > data.size()) break;

        if (rrType == 12 && name.contains(kServiceType, Qt::CaseInsensitive)) {
            int rOffset = offset;
            const QString instance = readDnsName(data, rOffset);
            found.name = instance.section('.', 0, 0);
            matchedService = true;
            if (rrTtl == 0) isGoodbye = true;
        } else if (rrType == 33 && rdLen >= 6 && name.contains(kServiceType, Qt::CaseInsensitive)) {
            found.port = qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData() + offset + 4));
            matchedService = true;
            if (rrTtl == 0) isGoodbye = true;
        } else if (rrType == 1 && rdLen == 4 && matchedService) {
            const quint32 ip = qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(data.constData() + offset));
            found.host = QHostAddress(ip).toString();
        } else if (rrType == 16 && matchedService) {
            int tOffset = offset;
            while (tOffset < offset + rdLen) {
                const auto kvLen = static_cast<quint8>(data[tOffset++]);
                if (tOffset + kvLen > offset + rdLen) break;
                const QString kv = QString::fromUtf8(data.mid(tOffset, kvLen));
                if (kv.startsWith("printers=")) {
                    found.printerCount = kv.mid(9).toInt();
                }
                tOffset += kvLen;
            }
        }
        offset += rdLen;
    }

    if (matchedService) {
        if (found.name.isEmpty()) found.name = found.host;
        const QString key = QStringLiteral("%1:%2").arg(found.name).arg(found.port);
        if (isGoodbye) {
            lastSeenMs_.remove(key);
            emit serverLost(found.name, found.port);
        } else {
            lastSeenMs_[key] = QDateTime::currentMSecsSinceEpoch();
            emit serverDiscovered(found);
        }
    }
}

} // namespace printedge::core::scan
