#pragma once

#include <QString>
#include <QVector>

namespace printedge::services::admin {

struct PrinterRuleItem {
    QString printerId;
    QString alias;
    bool isVirtualUsb = true;
};

struct ServerConfigData {
    QString serverName;
    quint64 idleReleaseSeconds = 60;
    QVector<PrinterRuleItem> rules;
};

struct DbStatusData {
    QString driver;
    quint32 migrationsApplied = 0;
    quint64 totalLogs = 0;
};

} // namespace printedge::services::admin
