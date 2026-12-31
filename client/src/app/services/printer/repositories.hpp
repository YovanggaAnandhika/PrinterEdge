#pragma once

#include <QObject>
#include <QVector>
#include <atomic>
#include <memory>
#include <thread>

#include "app/infra/transport/channel.hpp"
#include "app/services/printer/model.hpp"

namespace printedge::services::printer {

class PrinterRepository : public QObject {
    Q_OBJECT

public:
    explicit PrinterRepository(core::grpcclient::GrpcChannel* channel, QObject* parent = nullptr);
    ~PrinterRepository() override;

    void startWatchStream();
    void stopWatchStream();

signals:
    void printerConnected(const PrinterItem& item);
    void printerDisconnected(const QString& printerId);
    void printerUpdated(const PrinterItem& item);
    void streamError(const QString& message);

private:
    static PrinterItem fromProto(const printedge::printer::PrinterInfo& p);

    core::grpcclient::GrpcChannel* channel_ = nullptr;
    std::atomic<bool> watching_{false};
    std::unique_ptr<::grpc::ClientContext> watchCtx_;
    std::thread watchThread_;
};

} // namespace printedge::services::printer
