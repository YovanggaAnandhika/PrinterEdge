#include "app/infra/device/os.hpp"

#include <QDir>
#include <QFile>
#include <QProcess>

namespace printedge::core::link {

bool OsPrinter::registerNetworkPrinter(const QString& name, const QString& host, quint16 port, bool isVirtualPdf, QString& errorOut) {
    QString sanitized = name;
    sanitized.replace(' ', '_');
    const QString uri = QStringLiteral("socket://%1:%2").arg(host).arg(port);

#if defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
    QProcess proc;
#ifdef Q_OS_MACOS
    if (isVirtualPdf) {
        const QString ppdPath = QDir::tempPath() + QStringLiteral("/printedge_pdf.ppd");
        QFile ppdFile(ppdPath);
        if (ppdFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            ppdFile.write(
                "*PPD-Adobe: \"4.3\"\n"
                "*FormatVersion: \"4.3\"\n"
                "*FileVersion: \"1.0\"\n"
                "*LanguageVersion: English\n"
                "*LanguageEncoding: ISOLatin1\n"
                "*PCFileName: \"PEPDF.PPD\"\n"
                "*Manufacturer: \"PrintEdge\"\n"
                "*Product: \"(PrintEdge PDF)\"\n"
                "*ModelName: \"PrintEdge PDF Passthrough\"\n"
                "*ShortNickName: \"PrintEdge PDF\"\n"
                "*NickName: \"PrintEdge PDF Passthrough\"\n"
                "*PSVersion: \"(3010.000) 0\"\n"
                "*LanguageLevel: \"3\"\n"
                "*ColorDevice: True\n"
                "*DefaultColorSpace: RGB\n"
                "*Throughput: \"1\"\n"
                "*cupsVersion: 2.0\n"
                "*cupsManualCopies: False\n"
                "*cupsFilter2: \"application/pdf application/pdf 0 -\"\n"
                "*DefaultPageSize: A4\n"
                "*PageSize A4/A4: \"<</PageSize[595 842]>>setpagedevice\"\n"
                "*DefaultPageRegion: A4\n"
                "*PageRegion A4/A4: \"<</PageSize[595 842]>>setpagedevice\"\n"
                "*DefaultImageableArea: A4\n"
                "*ImageableArea A4/A4: \"0 0 595 842\"\n"
                "*DefaultPaperDimension: A4\n"
                "*PaperDimension A4/A4: \"595 842\"\n");
            ppdFile.close();
        }
        proc.start(QStringLiteral("lpadmin"),
                   {QStringLiteral("-p"), sanitized, QStringLiteral("-E"), QStringLiteral("-v"), uri,
                    QStringLiteral("-P"), ppdPath});
    } else {
        proc.start(QStringLiteral("lpadmin"),
                   {QStringLiteral("-p"), sanitized, QStringLiteral("-E"), QStringLiteral("-v"), uri,
                    QStringLiteral("-m"), QStringLiteral("drv:///sample.drv/generic.ppd")});
    }
#else
    Q_UNUSED(isVirtualPdf);
    proc.start(QStringLiteral("lpadmin"),
               {QStringLiteral("-p"), sanitized, QStringLiteral("-E"), QStringLiteral("-v"), uri,
                QStringLiteral("-m"), QStringLiteral("raw")});
#endif
    if (!proc.waitForFinished(5000)) {
        proc.kill();
        proc.waitForFinished(1000);
        errorOut = QStringLiteral("lpadmin timed out");
        return false;
    }
    if (proc.exitCode() != 0) {
        errorOut = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        return false;
    }
    return true;
#elif defined(Q_OS_WIN)
    Q_UNUSED(isVirtualPdf);
    const QString ps = QStringLiteral(
        "Add-PrinterPort -Name 'PE_%1_%2' -PrinterHostAddress '%1' -PortNumber %2; "
        "Add-Printer -Name '%3' -PortName 'PE_%1_%2' -DriverName 'Generic / Text Only'")
                           .arg(host)
                           .arg(port)
                           .arg(name);
    QProcess proc;
    proc.start(QStringLiteral("powershell"), {QStringLiteral("-NoProfile"), QStringLiteral("-Command"), ps});
    if (!proc.waitForFinished(8000)) {
        proc.kill();
        proc.waitForFinished(1000);
        errorOut = QStringLiteral("Add-Printer timed out");
        return false;
    }
    if (proc.exitCode() != 0) {
        errorOut = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        return false;
    }
    return true;
#else
    Q_UNUSED(uri);
    errorOut = QStringLiteral("Unsupported OS");
    return false;
#endif
}

bool OsPrinter::unregisterNetworkPrinter(const QString& name, QString& errorOut) {
    QString sanitized = name;
    sanitized.replace(' ', '_');
#if defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
    QProcess proc;
    proc.start(QStringLiteral("lpadmin"), {QStringLiteral("-x"), sanitized});
    if (!proc.waitForFinished(5000)) {
        proc.kill();
        proc.waitForFinished(1000);
        errorOut = QStringLiteral("lpadmin -x timed out");
        return false;
    }
    if (proc.exitCode() != 0) {
        errorOut = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        return false;
    }
    return true;
#elif defined(Q_OS_WIN)
    Q_UNUSED(isVirtualPdf);
    const QString ps = QStringLiteral("Remove-Printer -Name '%1'").arg(name);
    QProcess proc;
    proc.start(QStringLiteral("powershell"), {QStringLiteral("-NoProfile"), QStringLiteral("-Command"), ps});
    if (!proc.waitForFinished(8000)) {
        proc.kill();
        proc.waitForFinished(1000);
        errorOut = QStringLiteral("Remove-Printer timed out");
        return false;
    }
    if (proc.exitCode() != 0) {
        errorOut = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        return false;
    }
    return true;
#else
    errorOut = QStringLiteral("Unsupported OS");
    return false;
#endif
}

bool OsPrinter::isNetworkPrinterInstalled(const QString& name) {
    QString sanitized = name;
    sanitized.replace(' ', '_');
#if defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
    QProcess proc;
    proc.start(QStringLiteral("lpstat"), {QStringLiteral("-p"), sanitized});
    if (!proc.waitForFinished(2000)) {
        proc.kill();
        return false;
    }
    return proc.exitCode() == 0;
#elif defined(Q_OS_WIN)
    Q_UNUSED(isVirtualPdf);
    const QString ps = QStringLiteral("Get-Printer -Name '%1' -ErrorAction Stop").arg(name);
    QProcess proc;
    proc.start(QStringLiteral("powershell"), {QStringLiteral("-NoProfile"), QStringLiteral("-Command"), ps});
    if (!proc.waitForFinished(3000)) {
        proc.kill();
        return false;
    }
    return proc.exitCode() == 0;
#else
    Q_UNUSED(sanitized);
    return false;
#endif
}

} // namespace printedge::core::link
