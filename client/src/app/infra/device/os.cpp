#include "app/infra/device/os.hpp"

#include <QProcess>

namespace printedge::core::link {

bool OsPrinter::registerNetworkPrinter(const QString& name, const QString& host, quint16 port, QString& errorOut) {
    QString sanitized = name;
    sanitized.replace(' ', '_');
    const QString uri = QStringLiteral("socket://%1:%2").arg(host).arg(port);

#if defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
    QProcess proc;
#ifdef Q_OS_MACOS
    const QString model = QStringLiteral("drv:///sample.drv/generic.ppd");
#else
    const QString model = QStringLiteral("raw");
#endif
    proc.start(QStringLiteral("lpadmin"),
               {QStringLiteral("-p"), sanitized, QStringLiteral("-E"), QStringLiteral("-v"), uri,
                QStringLiteral("-m"), model});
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
