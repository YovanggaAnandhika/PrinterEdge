#pragma once

#include <QString>

namespace printedge::services::jobs {

struct PrintJobItem {
    qint64 id = 0;
    QString printerId;
    QString clientName;
    QString title;
    QString format;
    quint64 byteSize = 0;
    QString status;
    QString errorMessage;
    quint64 createdAt = 0;
    quint64 updatedAt = 0;
};

} // namespace printedge::services::jobs
