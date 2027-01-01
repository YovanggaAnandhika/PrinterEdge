#pragma once

#include <QObject>
#include "app/infra/device/spool.hpp"
#include "app/services/printer/repositories.hpp"

namespace printedge::services::printer {

class PrinterService : public QObject {
    Q_OBJECT

public:
    PrinterService(core::grpcclient::GrpcChannel* channel, QObject* parent = nullptr);

    void startWatch();
    void stopWatch();
    bool registerNetworkPrinter(const PrinterItem& item, QString& errorOut);
    bool unregisterNetworkPrinter(const PrinterItem& item, QString& errorOut);
    bool ensureSpoolBridge(const PrinterItem& item, QString& errorOut);
    bool isNetworkPrinterInstalled(const PrinterItem& item) const;
    bool sendTestPrint(const QString& printerId, QString& errorOut) const;
    bool listPdfOutputs(QVector<PdfOutputItem>& out, QString& errorOut);
    bool downloadPdf(const QString& filename, QByteArray& dataOut, QString& errorOut);
    bool getHardwareStatus(const QString& printerId, HardwareStatusItem& out, QString& errorOut);

signals:
    void printerConnected(const PrinterItem& item);
    void printerDisconnected(const QString& printerId);
    void printerUpdated(const PrinterItem& item);
    void streamConnected();
    void streamError(const QString& message);

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
    PrinterRepository repo_;
    core::link::SpoolBridge spool_;
};

} // namespace printedge::services::printer
