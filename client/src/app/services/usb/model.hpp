#pragma once

#include <QString>

namespace printedge::services::usb {

struct AttachResult {
    QString busId;
    quint32 usbipPort = 3240;
    quint64 leaseSeconds = 60;
};

} // namespace printedge::services::usb
