#pragma once

#include <QVector>
#include "app/infra/transport/channel.hpp"
#include "app/services/logs/model.hpp"

namespace printedge::services::logs {

class LogRepository {
public:
    explicit LogRepository(core::grpcclient::GrpcChannel* channel);
    bool listLogs(quint32 limit, QVector<PrintLogItem>& out, QString& errorOut);

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
};

} // namespace printedge::services::logs
