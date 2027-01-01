#include "app/services/jobs/repositories.hpp"
#include <chrono>

namespace printedge::services::jobs {

JobRepository::JobRepository(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), channel_(channel) {}

JobRepository::~JobRepository() {
    stopWatch();
}

bool JobRepository::listJobs(const QString& printerId, quint32 limit, QVector<PrintJobItem>& out, QString& errorOut) {
    out.clear();
    auto* stub = channel_->jobStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);
    printedge::jobs::ListJobsRequest req;
    req.set_printer_id(printerId.toStdString());
    req.set_limit(limit);
    printedge::jobs::ListJobsResponse resp;
    const auto st = stub->ListJobs(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    for (const auto& j : resp.jobs()) {
        out.append(fromProto(j));
    }
    return true;
}

bool JobRepository::cancelJob(qint64 jobId, QString& messageOut) {
    auto* stub = channel_->jobStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);
    printedge::jobs::JobActionRequest req;
    req.set_job_id(jobId);
    printedge::jobs::JobActionResponse resp;
    const auto st = stub->CancelJob(&ctx, req, &resp);
    if (!st.ok()) {
        messageOut = QString::fromStdString(st.error_message());
        return false;
    }
    messageOut = QString::fromStdString(resp.message());
    return resp.ok();
}

bool JobRepository::retryJob(qint64 jobId, QString& messageOut) {
    auto* stub = channel_->jobStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);
    printedge::jobs::JobActionRequest req;
    req.set_job_id(jobId);
    printedge::jobs::JobActionResponse resp;
    const auto st = stub->RetryJob(&ctx, req, &resp);
    if (!st.ok()) {
        messageOut = QString::fromStdString(st.error_message());
        return false;
    }
    messageOut = QString::fromStdString(resp.message());
    return resp.ok();
}

bool JobRepository::clearCompleted(const QString& printerId, QString& messageOut) {
    auto* stub = channel_->jobStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);
    printedge::jobs::ClearCompletedRequest req;
    req.set_printer_id(printerId.toStdString());
    printedge::jobs::JobActionResponse resp;
    const auto st = stub->ClearCompleted(&ctx, req, &resp);
    if (!st.ok()) {
        messageOut = QString::fromStdString(st.error_message());
        return false;
    }
    messageOut = QString::fromStdString(resp.message());
    return resp.ok();
}

void JobRepository::startWatch(const QString& printerId) {
    stopWatch();
    auto* stub = channel_->jobStub();
    if (!stub || !channel_->isLoggedIn()) return;

    watching_ = true;
    const std::string pid = printerId.toStdString();
    watchThread_ = std::thread([this, stub, pid]() {
        while (watching_) {
            watchCtx_ = std::make_unique<::grpc::ClientContext>();
            channel_->attachAuth(*watchCtx_);

            printedge::jobs::WatchJobsRequest req;
            req.set_printer_id(pid);
            auto reader = stub->WatchJobs(watchCtx_.get(), req);

            printedge::jobs::JobEvent ev;
            while (watching_ && reader->Read(&ev)) {
                if (ev.has_job()) {
                    emit jobUpdated(fromProto(ev.job()));
                }
            }

            const auto st = reader->Finish();
            if (!watching_) break;
            if (!st.ok()) {
                std::this_thread::sleep_for(std::chrono::seconds(2));
            }
        }
    });
}

void JobRepository::stopWatch() {
    watching_ = false;
    if (watchCtx_) watchCtx_->TryCancel();
    if (watchThread_.joinable()) watchThread_.join();
    watchCtx_.reset();
}

PrintJobItem JobRepository::fromProto(const printedge::jobs::PrintJobInfo& p) {
    PrintJobItem item;
    item.id = p.id();
    item.printerId = QString::fromStdString(p.printer_id());
    item.clientName = QString::fromStdString(p.client_name());
    item.title = QString::fromStdString(p.title());
    item.format = QString::fromStdString(p.format());
    item.byteSize = p.byte_size();
    item.status = QString::fromStdString(p.status());
    item.errorMessage = QString::fromStdString(p.error_message());
    item.createdAt = p.created_at();
    item.updatedAt = p.updated_at();
    return item;
}

} // namespace printedge::services::jobs
