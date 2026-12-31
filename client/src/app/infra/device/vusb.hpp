#pragma once

#include <QString>

namespace printedge::core::link {

class VirtualUsb {
public:
    static bool attach(const QString& host, const QString& busId, QString& errorOut);
    static bool detach(const QString& port, QString& errorOut);
    static bool findAttachedPort(const QString& busId, QString& portOut);
};

} // namespace printedge::core::link
