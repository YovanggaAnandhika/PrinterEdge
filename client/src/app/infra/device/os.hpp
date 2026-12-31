#pragma once

#include <QString>

namespace printedge::core::link {

class OsPrinter {
public:
    static bool registerNetworkPrinter(const QString& name, const QString& host, quint16 port, QString& errorOut);
    static bool unregisterNetworkPrinter(const QString& name, QString& errorOut);
    static bool isNetworkPrinterInstalled(const QString& name);
};

} // namespace printedge::core::link
