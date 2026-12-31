#pragma once

#include <QObject>
#include "app/services/logs/repositories.hpp"

namespace printedge::services::logs {

class LogService : public QObject {
    Q_OBJECT

public:
    LogService(core::grpcclient::GrpcChannel* channel, QObject* parent = nullptr);
    bool listLogs(quint32 limit, QVector<PrintLogItem>& out, QString& errorOut);

private:
    LogRepository repo_;
};

} // namespace printedge::services::logs
