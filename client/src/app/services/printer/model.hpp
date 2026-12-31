#pragma once

#include <QString>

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
};

} // namespace printedge::services::printer
