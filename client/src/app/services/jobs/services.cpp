#include "app/services/jobs/services.hpp"

namespace printedge::services::jobs {

JobService::JobService(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), repo_(channel, this) {
    connect(&repo_, &JobRepository::jobUpdated, this, &JobService::jobUpdated, Qt::QueuedConnection);
}

QVector<PrintJobItem> JobService::list(const QString& printerId, QString& errorOut) {
    QVector<PrintJobItem> out;
    repo_.listJobs(printerId, 30, out, errorOut);
    return out;
}

bool JobService::cancel(qint64 jobId, QString& messageOut) {
    return repo_.cancelJob(jobId, messageOut);
}

bool JobService::retry(qint64 jobId, QString& messageOut) {
    return repo_.retryJob(jobId, messageOut);
}

bool JobService::clearCompleted(const QString& printerId, QString& messageOut) {
    return repo_.clearCompleted(printerId, messageOut);
}

void JobService::startWatch(const QString& printerId) {
    repo_.startWatch(printerId);
}

void JobService::stopWatch() {
    repo_.stopWatch();
}

} // namespace printedge::services::jobs
