#include "app/services/printer/services.hpp"
#include "app/infra/device/os.hpp"
#include <QMetaObject>
#include <QThread>

namespace printedge::services::printer {

PrinterService::PrinterService(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), channel_(channel), repo_(channel, this), spool_(this) {
    connect(&repo_, &PrinterRepository::printerConnected, this, &PrinterService::printerConnected);
    connect(&repo_, &PrinterRepository::printerDisconnected, this, &PrinterService::printerDisconnected);
    connect(&repo_, &PrinterRepository::printerUpdated, this, &PrinterService::printerUpdated);
    connect(&repo_, &PrinterRepository::streamConnected, this, &PrinterService::streamConnected);
    connect(&repo_, &PrinterRepository::streamError, this, &PrinterService::streamError);
}

void PrinterService::startWatch() {
    repo_.startWatchStream();
}

void PrinterService::stopWatch() {
    spool_.stopAll();
    repo_.stopWatchStream();
}

bool PrinterService::ensureSpoolBridge(const PrinterItem& item, QString& errorOut) {
    const quint16 port = static_cast<quint16>(item.rawPort);
    if (QThread::currentThread() == spool_.thread()) {
        return spool_.startPort(channel_, item.id, port, errorOut);
    }
    bool ok = false;
    QString err;
    QMetaObject::invokeMethod(
        &spool_,
        [this, &ok, &err, id = item.id, port]() {
            ok = spool_.startPort(channel_, id, port, err);
        },
        Qt::BlockingQueuedConnection);
    errorOut = err;
    return ok;
}

bool PrinterService::registerNetworkPrinter(const PrinterItem& item, QString& errorOut) {
    const quint16 port = static_cast<quint16>(item.rawPort);
    if (!ensureSpoolBridge(item, errorOut)) {
        return false;
    }
    const QString name = item.alias.isEmpty() ? item.product : item.alias;
    const bool isVirtualPdf = (item.id == QStringLiteral("virtual:pdf:001"));
    return core::link::OsPrinter::registerNetworkPrinter(name, QStringLiteral("127.0.0.1"), port, isVirtualPdf, errorOut);
}

bool PrinterService::unregisterNetworkPrinter(const PrinterItem& item, QString& errorOut) {
    const quint16 port = static_cast<quint16>(item.rawPort);
    if (QThread::currentThread() == spool_.thread()) {
        spool_.stopPort(port);
    } else {
        QMetaObject::invokeMethod(&spool_, [this, port]() { spool_.stopPort(port); }, Qt::BlockingQueuedConnection);
    }
    const QString name = item.alias.isEmpty() ? item.product : item.alias;
    return core::link::OsPrinter::unregisterNetworkPrinter(name, errorOut);
}

bool PrinterService::isNetworkPrinterInstalled(const PrinterItem& item) const {
    const QString name = item.alias.isEmpty() ? item.product : item.alias;
    return core::link::OsPrinter::isNetworkPrinterInstalled(name);
}

bool PrinterService::sendTestPrint(const QString& printerId, QString& errorOut) const {
    return core::link::SpoolBridge::sendTestPrint(channel_, printerId, errorOut);
}

bool PrinterService::listPdfOutputs(QVector<PdfOutputItem>& out, QString& errorOut) {
    return repo_.listPdfOutputs(out, errorOut);
}

bool PrinterService::downloadPdf(const QString& filename, QByteArray& dataOut, QString& errorOut) {
    return repo_.downloadPdf(filename, dataOut, errorOut);
}

bool PrinterService::getHardwareStatus(const QString& printerId, HardwareStatusItem& out, QString& errorOut) {
    return repo_.getHardwareStatus(printerId, out, errorOut);
}

} // namespace printedge::services::printer
