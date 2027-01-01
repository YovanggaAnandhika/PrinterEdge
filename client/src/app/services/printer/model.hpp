#pragma once

#include <QString>
#include <QStringList>

namespace printedge::services::printer {

struct PrinterItem {
    QString id;
    quint32 vendorId = 0;
    quint32 productId = 0;
    QString serial;
    QString manufacturer;
    QString product;
    QString alias;
    QString busId;
    bool isVirtualUsb = true;
    bool locked = false;
    QString lockedBy;
    quint32 rawPort = 9100;
    QString ieee1284Id;
    QStringList protocols;
};

struct PdfOutputItem {
    QString filename;
    quint64 sizeBytes = 0;
    quint64 modifiedUnix = 0;
};

struct HardwareStatusItem {
    bool online = false;
    bool paperOut = false;
    bool error = false;
    QString summary;
};

} // namespace printedge::services::printer
