#pragma once

#include <QObject>
#include <QVector>

#include "app/services/jobs/repositories.hpp"

namespace printedge::services::jobs {

class JobService : public QObject {
    Q_OBJECT

public:
    explicit JobService(core::grpcclient::GrpcChannel* channel, QObject* parent = nullptr);

    QVector<PrintJobItem> list(const QString& printerId, QString& errorOut);
    bool cancel(qint64 jobId, QString& messageOut);
    bool retry(qint64 jobId, QString& messageOut);
    bool clearCompleted(const QString& printerId, QString& messageOut);

    void startWatch(const QString& printerId);
    void stopWatch();

signals:
    void jobUpdated(const printedge::services::jobs::PrintJobItem& job);

private:
    JobRepository repo_;
};

} // namespace printedge::services::jobs
