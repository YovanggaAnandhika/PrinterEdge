#pragma once

#include <QString>

namespace printedge::services::logs {

struct PrintLogItem {
    qint64 id = 0;
    QString printerId;
    QString clientName;
    quint64 bytesCount = 0;
    QString status;
    quint64 createdAtUnix = 0;
};

} // namespace printedge::services::logs
