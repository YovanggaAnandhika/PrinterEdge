#include "app/services/logs/repositories.hpp"

namespace printedge::services::logs {

LogRepository::LogRepository(core::grpcclient::GrpcChannel* channel) : channel_(channel) {}

bool LogRepository::listLogs(quint32 limit, QVector<PrintLogItem>& out, QString& errorOut) {
    auto* stub = channel_->logStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::logs::ListLogsRequest req;
    req.set_limit(limit);

    printedge::logs::ListLogsResponse resp;
    const auto st = stub->ListLogs(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }

    out.clear();
    for (const auto& l : resp.logs()) {
        out.append(PrintLogItem{
            l.id(),
            QString::fromStdString(l.printer_id()),
            QString::fromStdString(l.client_name()),
            l.bytes_count(),
            QString::fromStdString(l.status()),
            l.created_at_unix(),
        });
    }
    return true;
}

} // namespace printedge::services::logs
