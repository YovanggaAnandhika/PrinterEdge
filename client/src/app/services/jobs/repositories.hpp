#pragma once

#include <QObject>
#include <QVector>
#include <atomic>
#include <memory>
#include <thread>

#include "app/infra/transport/channel.hpp"
#include "app/services/jobs/model.hpp"

namespace printedge::services::jobs {

class JobRepository : public QObject {
    Q_OBJECT

public:
    explicit JobRepository(core::grpcclient::GrpcChannel* channel, QObject* parent = nullptr);
    ~JobRepository() override;

    bool listJobs(const QString& printerId, quint32 limit, QVector<PrintJobItem>& out, QString& errorOut);
    bool cancelJob(qint64 jobId, QString& messageOut);
    bool retryJob(qint64 jobId, QString& messageOut);
    bool clearCompleted(const QString& printerId, QString& messageOut);

    void startWatch(const QString& printerId);
    void stopWatch();

signals:
    void jobUpdated(const printedge::services::jobs::PrintJobItem& job);

private:
    static PrintJobItem fromProto(const printedge::jobs::PrintJobInfo& p);

    core::grpcclient::GrpcChannel* channel_ = nullptr;
    std::atomic<bool> watching_{false};
    std::thread watchThread_;
    std::unique_ptr<::grpc::ClientContext> watchCtx_;
};

} // namespace printedge::services::jobs
