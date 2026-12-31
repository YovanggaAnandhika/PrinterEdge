#include "app/infra/device/vusb.hpp"

#include <QEventLoop>
#include <QProcess>
#include <QTimer>

namespace printedge::core::link {

namespace {
bool runWithEventLoop(QProcess& proc, int timeoutMs, QString& errOut, const QString& fallbackErr) {
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    bool timedOut = false;

    QObject::connect(&proc, &QProcess::finished, &loop, &QEventLoop::quit);
    QObject::connect(&proc, &QProcess::errorOccurred, &loop, &QEventLoop::quit);
    QObject::connect(&timer, &QTimer::timeout, &loop, [&]() {
        timedOut = true;
        proc.kill();
        loop.quit();
    });

    timer.start(timeoutMs);
    loop.exec();

    if (timedOut) {
        errOut = QStringLiteral("usbip command timed out");
        return false;
    }
    if (proc.exitStatus() != QProcess::NormalExit || proc.exitCode() != 0) {
        errOut = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        if (errOut.isEmpty()) errOut = fallbackErr;
        return false;
    }
    return true;
}
} // namespace

bool VirtualUsb::attach(const QString& host, const QString& busId, QString& errorOut) {
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
    QProcess proc;
    proc.start(QStringLiteral("usbip"),
               {QStringLiteral("attach"), QStringLiteral("-r"), host, QStringLiteral("-b"), busId});
    return runWithEventLoop(
        proc, 8000, errorOut,
        QStringLiteral("usbip attach failed (ensure usbip-win2 / vhci-hcd is installed)"));
#else
    Q_UNUSED(host);
    Q_UNUSED(busId);
    errorOut = QStringLiteral("Virtual USB (USB/IP) is supported on Windows/Linux; use Network mode on macOS");
    return false;
#endif
}

bool VirtualUsb::detach(const QString& port, QString& errorOut) {
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
    QProcess proc;
    proc.start(QStringLiteral("usbip"), {QStringLiteral("detach"), QStringLiteral("-p"), port});
    return runWithEventLoop(proc, 5000, errorOut, QStringLiteral("usbip detach failed"));
#else
    Q_UNUSED(port);
    Q_UNUSED(errorOut);
    return true;
#endif
}

bool VirtualUsb::findAttachedPort(const QString& busId, QString& portOut) {
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
    if (busId.isEmpty()) return false;
    QProcess proc;
    proc.start(QStringLiteral("usbip"), {QStringLiteral("port")});
    QString err;
    if (!runWithEventLoop(proc, 3000, err, QStringLiteral("usbip port failed"))) {
        return false;
    }
    const QString out = QString::fromUtf8(proc.readAllStandardOutput());
    QString currentPort;
    for (const QString& line : out.split('\n')) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(QStringLiteral("Port "))) {
            currentPort = trimmed.section(' ', 1, 1).remove(':');
        } else if (!currentPort.isEmpty() && trimmed.contains(busId)) {
            portOut = currentPort;
            return true;
        }
    }
    return false;
#else
    Q_UNUSED(busId);
    Q_UNUSED(portOut);
    return false;
#endif
}

} // namespace printedge::core::link
