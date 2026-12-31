#include "app/services/logs/services.hpp"

namespace printedge::services::logs {

LogService::LogService(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), repo_(channel) {}

bool LogService::listLogs(quint32 limit, QVector<PrintLogItem>& out, QString& errorOut) {
    return repo_.listLogs(limit, out, errorOut);
}

} // namespace printedge::services::logs
