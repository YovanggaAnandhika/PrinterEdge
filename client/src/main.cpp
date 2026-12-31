#include <QApplication>
#include <QPalette>
#include <QSocketNotifier>
#include <QToolTip>
#include <csignal>

#ifndef Q_OS_WIN
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "app/ui/tray/window.hpp"

namespace {
#ifndef Q_OS_WIN
int gSigFd[2] = {-1, -1};

void handleSignal(int) {
    const char byte = 1;
    if (gSigFd[0] >= 0) {
        const ssize_t ignored = ::write(gSigFd[0], &byte, sizeof(byte));
        Q_UNUSED(ignored);
    }
}
#endif
} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QPalette tipPal = QToolTip::palette();
    tipPal.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#FFFFFF")));
    tipPal.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#0F172A")));
    QToolTip::setPalette(tipPal);

#ifndef Q_OS_WIN
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, gSigFd) == 0) {
        auto* notifier = new QSocketNotifier(gSigFd[1], QSocketNotifier::Read, &app);
        QObject::connect(notifier, &QSocketNotifier::activated, &app, [&app, notifier]() {
            notifier->setEnabled(false);
            char tmp = 0;
            const ssize_t ignored = ::read(gSigFd[1], &tmp, sizeof(tmp));
            Q_UNUSED(ignored);
            app.quit();
        });
        std::signal(SIGTERM, handleSignal);
        std::signal(SIGINT, handleSignal);
    }
#endif

    printedge::ui::TrayWindow window;
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &window, &printedge::ui::TrayWindow::shutdown);
    window.show();
    return app.exec();
}
