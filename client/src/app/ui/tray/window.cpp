#include "app/ui/tray/window.hpp"
#include "app/ui/components/footer/widget.hpp"
#include "app/ui/theme/icons.hpp"
#include "app/ui/theme/style.hpp"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QHostInfo>
#include <QMenu>
#include <QMetaObject>
#include <QSettings>
#include <QShortcut>
#include <QSplitter>
#include <QStandardPaths>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <thread>

namespace printedge::ui {

TrayWindow::TrayWindow(QWidget* parent)
    : QMainWindow(parent),
      scanner_(new printedge::core::scan::Scanner(this)),
      authService_(new printedge::services::auth::AuthService(&channel_, this)),
      printerService_(new printedge::services::printer::PrinterService(&channel_, this)),
      jobService_(new printedge::services::jobs::JobService(&channel_, this)),
      logService_(new printedge::services::logs::LogService(&channel_, this)),
      usbService_(new printedge::services::usb::UsbService(&channel_, this)),
      adminService_(new printedge::services::admin::AdminService(&channel_, this)),
      trayIcon_(new QSystemTrayIcon(this)) {
    setWindowTitle(QStringLiteral("PrintEdge"));
    resize(900, 560);
    setStyleSheet(theme::appStyleSheet());

    rootStack_ = new QStackedWidget(this);
    rootStack_->setObjectName(QStringLiteral("RootShell"));

    auto* authContainer = new QWidget(rootStack_);
    auto* authLay = new QVBoxLayout(authContainer);
    authLay->setContentsMargins(0, 0, 0, 0);
    authLay->setSpacing(0);
    authPage_ = new pages::AuthPage(authContainer);
    authLay->addWidget(authPage_, 1);
    authLay->addWidget(new components::FooterWidget(authContainer));
    rootStack_->addWidget(authContainer);

    auto* shell = new QWidget(rootStack_);
    shell->setObjectName(QStringLiteral("RootShell"));
    auto* root = new QHBoxLayout(shell);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* splitter = new QSplitter(Qt::Horizontal, shell);
    splitter->setHandleWidth(2);
    splitter->setChildrenCollapsible(false);
    splitter->setStyleSheet(QStringLiteral(
        "QSplitter::handle { background-color: #0F172A; }"
        "QSplitter::handle:hover { background-color: #2563EB; }"));

    sidebar_ = new components::SidebarWidget(splitter);

    auto* rightPane = new QWidget(shell);
    auto* rightLay = new QVBoxLayout(rightPane);
    rightLay->setContentsMargins(0, 0, 0, 0);
    rightLay->setSpacing(0);

    auto* globalHeader = new QFrame(rightPane);
    globalHeader->setObjectName(QStringLiteral("TopBar"));
    globalHeader->setFixedHeight(64);
    auto* ghLay = new QHBoxLayout(globalHeader);
    ghLay->setContentsMargins(28, 0, 28, 0);
    ghLay->setSpacing(12);

    breadcrumbLabel_ = new QLabel(QStringLiteral("PrintEdge-STB"), globalHeader);
    breadcrumbLabel_->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600; color: #0F172A;"));

    auto* userInfoCol = new QVBoxLayout();
    userInfoCol->setContentsMargins(0, 0, 0, 0);
    userInfoCol->setSpacing(2);
    userInfoCol->setAlignment(Qt::AlignVCenter);
    headerUserLabel_ = new QLabel(QStringLiteral("user"), globalHeader);
    headerUserLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    headerUserLabel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    headerUserLabel_->setStyleSheet(QStringLiteral("font-size: 13px; font-weight: 600; color: #0F172A;"));
    headerRoleLabel_ = new QLabel(QStringLiteral("User"), globalHeader);
    headerRoleLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    headerRoleLabel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    headerRoleLabel_->setStyleSheet(QStringLiteral("font-size: 11px; color: #64748B;"));
    userInfoCol->addWidget(headerUserLabel_);
    userInfoCol->addWidget(headerRoleLabel_);

    avatarBtn_ = new QPushButton(QStringLiteral("U"), globalHeader);
    avatarBtn_->setFixedSize(36, 36);
    avatarBtn_->setCursor(Qt::PointingHandCursor);
    avatarBtn_->setToolTip(QStringLiteral("Profil"));
    avatarBtn_->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #0F172A; color: #FFFFFF; border: 2px solid #0F172A; "
        "border-radius: 0px; font-size: 14px; font-weight: 900; }"
        "QPushButton:hover { background-color: #1E293B; }"));
    connect(avatarBtn_, &QPushButton::clicked, this, &TrayWindow::onProfileAnchorClicked);

    ghLay->addWidget(breadcrumbLabel_);
    ghLay->addStretch();
    ghLay->addLayout(userInfoCol);
    ghLay->addWidget(avatarBtn_);
    rightLay->addWidget(globalHeader);

    feedbackBanner_ = new QLabel(rightPane);
    feedbackBanner_->setContentsMargins(28, 10, 28, 10);
    feedbackBanner_->setVisible(false);
    rightLay->addWidget(feedbackBanner_);

    stack_ = new QStackedWidget(rightPane);
    printersPage_ = new pages::PrintersPage(stack_);
    configPage_ = new pages::ConfigPage(authService_, logService_, adminService_, stack_);
    accountsPage_ = new pages::AccountsPage(authService_, stack_);
    profilePage_ = new pages::ProfilePage(authService_, stack_);
    printerDetailPage_ = new pages::PrinterDetailPage(stack_);

    stack_->addWidget(printersPage_);       // 0
    stack_->addWidget(configPage_);         // 1
    stack_->addWidget(accountsPage_);       // 2
    stack_->addWidget(profilePage_);        // 3
    stack_->addWidget(printerDetailPage_);  // 4

    rightLay->addWidget(stack_, 1);
    rightLay->addWidget(new components::FooterWidget(rightPane));

    splitter->addWidget(sidebar_);
    splitter->addWidget(rightPane);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({196, 704});

    connect(splitter, &QSplitter::splitterMoved, this, [this](int, int) {
        sidebar_->setCompact(sidebar_->width() < 130);
    });

    root->addWidget(splitter, 1);
    rootStack_->addWidget(shell);
    setCentralWidget(rootStack_);

    trayIcon_->setIcon(style()->standardIcon(QStyle::SP_DriveNetIcon));
    auto* trayMenu = new QMenu(this);
    trayMenu->addAction(QStringLiteral("Buka PrintEdge"), this, &QWidget::showNormal);
    trayMenu->addAction(QStringLiteral("Keluar"), qApp, &QCoreApplication::quit);
    trayIcon_->setContextMenu(trayMenu);
    trayIcon_->show();

    connect(sidebar_, &components::SidebarWidget::navSelected, this, &TrayWindow::switchPage);
    connect(scanner_, &printedge::core::scan::Scanner::serverDiscovered,
            authPage_, &pages::AuthPage::upsertServer);
    connect(scanner_, &printedge::core::scan::Scanner::serverLost,
            authPage_, &pages::AuthPage::markServerOffline);
    connect(authPage_, &pages::AuthPage::scanRequested,
            scanner_, &printedge::core::scan::Scanner::scanNow);
    connect(authPage_, &pages::AuthPage::checkUsernameRequested,
            this, &TrayWindow::onCheckUsernameRequested);
    connect(authPage_, &pages::AuthPage::loginRequested,
            this, &TrayWindow::onLoginRequested);
    connect(authPage_, &pages::AuthPage::seederRequested,
            this, &TrayWindow::onSeederRequested);

    connect(printerService_, &printedge::services::printer::PrinterService::printerConnected,
            this, &TrayWindow::onPrinterConnected, Qt::QueuedConnection);
    connect(printerService_, &printedge::services::printer::PrinterService::printerDisconnected,
            this, &TrayWindow::onPrinterDisconnected, Qt::QueuedConnection);
    connect(printerService_, &printedge::services::printer::PrinterService::printerUpdated,
            this, &TrayWindow::onPrinterUpdated, Qt::QueuedConnection);
    connect(printerService_, &printedge::services::printer::PrinterService::streamConnected,
            this, [this]() {
        const QString base = breadcrumbLabel_->text().section(QStringLiteral(" — "), 0, 0);
        breadcrumbLabel_->setText(base);
    }, Qt::QueuedConnection);
    connect(printerService_, &printedge::services::printer::PrinterService::streamError,
            this, [this](const QString&) {
        const QString base = breadcrumbLabel_->text().section(QStringLiteral(" — "), 0, 0);
        breadcrumbLabel_->setText(QStringLiteral("%1 — Menghubungkan ulang...").arg(base));
    }, Qt::QueuedConnection);

    connect(printersPage_, &pages::PrintersPage::printerSelected, this, &TrayWindow::openPrinterDetail);
    connect(printersPage_, &pages::PrintersPage::attachUsbRequested, this, &TrayWindow::onAttachUsb);
    connect(printersPage_, &pages::PrintersPage::detachUsbRequested, this, &TrayWindow::onDetachUsb);
    connect(printersPage_, &pages::PrintersPage::addNetworkRequested, this, &TrayWindow::onAddNetworkPrinter);
    connect(printersPage_, &pages::PrintersPage::testPrintRequested, this, &TrayWindow::onTestPrint);

    connect(printerDetailPage_, &pages::PrinterDetailPage::backRequested, this, [this]() {
        jobService_->stopWatch();
        sidebar_->setActiveNav(0);
        switchPage(0);
    });
    connect(jobService_, &printedge::services::jobs::JobService::jobUpdated, this, [this](const printedge::services::jobs::PrintJobItem& job) {
        if (stack_->currentIndex() == 4 && printerDetailPage_->currentPrinterId() == job.printerId) {
            printerDetailPage_->upsertJob(job);
        }
    });
    connect(printerDetailPage_, &pages::PrinterDetailPage::retryJobRequested, this, [this](qint64 jobId) {
        std::thread([this, jobId]() {
            QString msg;
            const bool ok = jobService_->retry(jobId, msg);
            QMetaObject::invokeMethod(this, [this, ok, msg]() {
                showBanner(msg, !ok);
            }, Qt::QueuedConnection);
        }).detach();
    });
    connect(printerDetailPage_, &pages::PrinterDetailPage::cancelJobRequested, this, [this](qint64 jobId) {
        std::thread([this, jobId]() {
            QString msg;
            const bool ok = jobService_->cancel(jobId, msg);
            QMetaObject::invokeMethod(this, [this, ok, msg]() {
                showBanner(msg, !ok);
            }, Qt::QueuedConnection);
        }).detach();
    });
    connect(printerDetailPage_, &pages::PrinterDetailPage::clearCompletedJobsRequested, this, [this](const QString& printerId) {
        std::thread([this, printerId]() {
            QString msg;
            const bool ok = jobService_->clearCompleted(printerId, msg);
            QString listErr;
            const auto jobs = jobService_->list(printerId, listErr);
            QMetaObject::invokeMethod(this, [this, printerId, ok, msg, jobs]() {
                showBanner(msg, !ok);
                if (printerDetailPage_->currentPrinterId() == printerId) {
                    printerDetailPage_->setJobs(jobs);
                }
            }, Qt::QueuedConnection);
        }).detach();
    });
    connect(printerDetailPage_, &pages::PrinterDetailPage::attachUsbRequested, this, &TrayWindow::onAttachUsb);
    connect(printerDetailPage_, &pages::PrinterDetailPage::detachUsbRequested, this, &TrayWindow::onDetachUsb);
    connect(printerDetailPage_, &pages::PrinterDetailPage::addNetworkRequested, this, &TrayWindow::onAddNetworkPrinter);
    connect(printerDetailPage_, &pages::PrinterDetailPage::testPrintRequested, this, &TrayWindow::onTestPrint);
    connect(printerDetailPage_, &pages::PrinterDetailPage::refreshHardwareRequested, this, [this](const QString& printerId) {
        std::thread([this, printerId]() {
            printedge::services::printer::HardwareStatusItem st;
            QString err;
            const bool ok = printerService_->getHardwareStatus(printerId, st, err);
            QMetaObject::invokeMethod(this, [this, printerId, ok, st, err]() {
                if (!ok) {
                    showBanner(err, true);
                    return;
                }
                if (printerDetailPage_->currentPrinterId() == printerId) {
                    printerDetailPage_->setHardwareStatus(st);
                }
            }, Qt::QueuedConnection);
        }).detach();
    });
    connect(printerDetailPage_, &pages::PrinterDetailPage::downloadPdfRequested, this, [this](const QString& filename) {
        showBanner(QStringLiteral("Mengunduh %1...").arg(filename));
        std::thread([this, filename]() {
            QByteArray data;
            QString err;
            const bool ok = printerService_->downloadPdf(filename, data, err);
            QMetaObject::invokeMethod(this, [this, filename, ok, data, err]() {
                if (!ok) {
                    showBanner(err, true);
                    return;
                }
                const QString dlDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
                QDir().mkpath(dlDir);
                const QString dest = dlDir + QDir::separator() + filename;
                QFile f(dest);
                if (!f.open(QIODevice::WriteOnly)) {
                    showBanner(QStringLiteral("Gagal menyimpan file: %1").arg(dest), true);
                    return;
                }
                f.write(data);
                f.close();
                showBanner(QStringLiteral("PDF disimpan: %1").arg(dest));
                QDesktopServices::openUrl(QUrl::fromLocalFile(dest));
            }, Qt::QueuedConnection);
        }).detach();
    });

    connect(configPage_, &pages::ConfigPage::viewPrinterRequested,
            this, [this](const printedge::services::printer::PrinterItem& item) {
        sidebar_->setActiveNav(0);
        openPrinterDetail(item);
    });

    scanner_->start();
    tryRestoreSession();

    auto* escShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), shell);
    escShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(escShortcut, &QShortcut::activated, this, [this]() {
        if (rootStack_->currentIndex() != 1) return;
        if (stack_->currentIndex() == 1 && configPage_->isInRuleEdit()) {
            configPage_->backToTabs();
        } else if (stack_->currentIndex() == 2 && accountsPage_->isInForm()) {
            accountsPage_->backToList();
        } else if (stack_->currentIndex() != 0) {
            sidebar_->setActiveNav(0);
            switchPage(0);
        } else {
            onDisconnectClicked();
        }
    });
}

void TrayWindow::closeEvent(QCloseEvent* event) {
    shutdown();
    event->accept();
    QCoreApplication::quit();
}

void TrayWindow::shutdown() {
    printerService_->stopWatch();
    if (trayIcon_) trayIcon_->hide();
}

void TrayWindow::showBanner(const QString& message, bool isError) {
    if (message.isEmpty()) {
        feedbackBanner_->setVisible(false);
        return;
    }
    feedbackBanner_->setStyleSheet(isError
        ? QStringLiteral("background-color: #FEE2E2; color: #991B1B; font-size: 12px; font-weight: 700; border-bottom: 2px solid #0F172A;")
        : QStringLiteral("background-color: #D1FAE5; color: #065F46; font-size: 12px; font-weight: 700; border-bottom: 2px solid #0F172A;"));
    feedbackBanner_->setText(message);
    feedbackBanner_->setVisible(true);
}

void TrayWindow::openPrinterDetail(const printedge::services::printer::PrinterItem& item) {
    feedbackBanner_->setVisible(false);
    printerDetailPage_->setPrinter(item);
    printerDetailPage_->setInstalled(installedPrinters_.contains(item.id));
    stack_->setCurrentIndex(4);
    jobService_->startWatch(item.id);

    const QString printerId = item.id;
    std::thread([this, printerId]() {
        printedge::services::printer::HardwareStatusItem st;
        QString hwErr;
        const bool hwOk = printerService_->getHardwareStatus(printerId, st, hwErr);
        QString jobErr;
        const auto jobs = jobService_->list(printerId, jobErr);
        QVector<printedge::services::printer::PdfOutputItem> pdfs;
        if (printerId == QStringLiteral("virtual:pdf:001")) {
            QString pdfErr;
            printerService_->listPdfOutputs(pdfs, pdfErr);
        }
        QMetaObject::invokeMethod(this, [this, printerId, hwOk, st, jobs, pdfs]() {
            if (printerDetailPage_->currentPrinterId() != printerId) return;
            if (hwOk) printerDetailPage_->setHardwareStatus(st);
            printerDetailPage_->setJobs(jobs);
            if (printerId == QStringLiteral("virtual:pdf:001")) {
                printerDetailPage_->setPdfOutputs(pdfs);
            }
        }, Qt::QueuedConnection);
    }).detach();
}

void TrayWindow::switchPage(int index) {
    feedbackBanner_->setVisible(false);
    stack_->setCurrentIndex(index);
    if (index == 1) {
        configPage_->backToTabs();
        configPage_->refresh(printers_);
    } else if (index == 2) {
        accountsPage_->backToList();
        accountsPage_->refresh();
    } else if (index == 3) {
        profilePage_->refresh();
    }
}

void TrayWindow::onProfileAnchorClicked() {
    QMenu menu(this);
    menu.setStyleSheet(QStringLiteral(
        "QMenu { background-color: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; padding: 0px; }"
        "QMenu::item { padding: 10px 20px 10px 14px; border-radius: 0px; color: #0F172A; font-size: 13px; font-weight: 700; }"
        "QMenu::item:selected { background-color: #0F172A; color: #FFFFFF; }"
        "QMenu::separator { height: 2px; background-color: #0F172A; margin: 0px; }"));

    menu.addAction(theme::makeIcon(theme::IconKind::Key), QStringLiteral("Profil && Ganti PIN"), this, [this]() {
        sidebar_->clearSelection();
        switchPage(3);
    });

    menu.addSeparator();
    menu.addAction(
        theme::makeIcon(theme::IconKind::Logout, QColor(QStringLiteral("#DC2626"))),
        QStringLiteral("Logout"),
        this,
        &TrayWindow::onDisconnectClicked);

    const QPoint pos = avatarBtn_->mapToGlobal(QPoint(avatarBtn_->width() - menu.sizeHint().width(), avatarBtn_->height() + 6));
    menu.exec(pos);
}

void TrayWindow::onCheckUsernameRequested(const QString& host, quint16 port, const QString& username) {
    authService_->connectTo(host, port);
    bool exists = false;
    QString err;
    if (!authService_->checkUsername(username, exists, err)) {
        authPage_->setUsernameError(QStringLiteral("Gagal terhubung ke server: %1").arg(err));
        return;
    }
    if (!exists) {
        authPage_->setUsernameError(QStringLiteral("Username tidak ditemukan."));
        return;
    }
    authPage_->proceedToPinStep();
}

void TrayWindow::enterShell(const QString& serverName, const QString& username) {
    const QString roleStr = authService_->isAdmin() ? QStringLiteral("Administrator") : QStringLiteral("User");
    breadcrumbLabel_->setText(serverName.isEmpty() ? channel_.host() : serverName);
    headerUserLabel_->setText(username);
    headerRoleLabel_->setText(roleStr);
    avatarBtn_->setText(username.left(1).toUpper());

    printerService_->startWatch();
    sidebar_->setActiveNav(0);
    switchPage(0);
    rootStack_->setCurrentIndex(1);
}

void TrayWindow::tryRestoreSession() {
    QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
    const QString host = settings.value(QStringLiteral("session/host")).toString();
    const quint16 port = static_cast<quint16>(settings.value(QStringLiteral("session/port"), 0).toUInt());
    const QString serverName = settings.value(QStringLiteral("session/serverName")).toString();
    const QString username = settings.value(QStringLiteral("session/username")).toString();
    const QString token = settings.value(QStringLiteral("session/token")).toString();
    if (host.isEmpty() || port == 0 || username.isEmpty() || token.isEmpty()) return;

    if (authService_->restoreSession(host, port, token, username)) {
        enterShell(serverName, username);
    } else {
        settings.remove(QStringLiteral("session"));
    }
}

void TrayWindow::onLoginRequested(const QString& host, quint16 port, const QString& serverName, const QString& username, const QString& pin) {
    printerService_->stopWatch();
    printers_.clear();
    printersPage_->setPrinters(printers_);
    authService_->connectTo(host, port);

    QString err;
    if (!authService_->login(username, pin, QHostInfo::localHostName(), err)) {
        authPage_->setPinError(QStringLiteral("PIN salah atau server tidak merespons."));
        return;
    }

    QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
    settings.setValue(QStringLiteral("session/host"), host);
    settings.setValue(QStringLiteral("session/port"), port);
    settings.setValue(QStringLiteral("session/serverName"), serverName);
    settings.setValue(QStringLiteral("session/username"), username);
    settings.setValue(QStringLiteral("session/token"), channel_.token());

    enterShell(serverName, username);
}

void TrayWindow::onSeederRequested(const QString& host, quint16 port, const QString& adminPin, bool demo) {
    authService_->connectTo(host, port);
    QString err;
    if (!authService_->login(QStringLiteral("admin"), adminPin, QHostInfo::localHostName(), err)) {
        authPage_->setSeederFeedback(QStringLiteral("Seeder gagal: PIN Admin salah."), true);
        return;
    }
    if (!authService_->isAdmin()) {
        authPage_->setSeederFeedback(QStringLiteral("Seeder memerlukan PIN Admin."), true);
        return;
    }
    if (!adminService_->runSeed(demo, err)) {
        authPage_->setSeederFeedback(err, true);
        return;
    }
    authPage_->setSeederFeedback(
        demo ? QStringLiteral("Seeder Demo berhasil dijalankan.") : QStringLiteral("Seeder Dasar berhasil dijalankan."));
}

void TrayWindow::onDisconnectClicked() {
    printerService_->stopWatch();
    printers_.clear();
    printersPage_->setPrinters(printers_);
    QSettings(QStringLiteral("PrintEdge"), QStringLiteral("Client")).remove(QStringLiteral("session"));
    authPage_->resetToConnect();
    rootStack_->setCurrentIndex(0);
}

void TrayWindow::onPrinterConnected(const printedge::services::printer::PrinterItem& item) {
    if (printerService_->isNetworkPrinterInstalled(item)) {
        installedPrinters_.insert(item.id);
        QString bridgeErr;
        printerService_->ensureSpoolBridge(item, bridgeErr);
    } else {
        installedPrinters_.remove(item.id);
    }
    printersPage_->setInstalledPrinters(installedPrinters_);

    for (auto& p : printers_) {
        if (p.id == item.id) {
            p = item;
            printersPage_->setPrinters(printers_);
            configPage_->updatePrinters(printers_);
            if (stack_->currentIndex() == 4 && printerDetailPage_->currentPrinterId() == item.id) {
                printerDetailPage_->setPrinter(item);
            }
            return;
        }
    }
    printers_.append(item);
    printersPage_->setPrinters(printers_);
    configPage_->updatePrinters(printers_);
}

void TrayWindow::onPrinterDisconnected(const QString& printerId) {
    printers_.erase(
        std::remove_if(printers_.begin(), printers_.end(),
                       [&](const auto& p) { return p.id == printerId; }),
        printers_.end());
    printersPage_->setPrinters(printers_);
    configPage_->updatePrinters(printers_);
    if (stack_->currentIndex() == 4 && printerDetailPage_->currentPrinterId() == printerId) {
        sidebar_->setActiveNav(0);
        switchPage(0);
    }
}

void TrayWindow::onPrinterUpdated(const printedge::services::printer::PrinterItem& item) {
    onPrinterConnected(item);
}

void TrayWindow::onAttachUsb(const printedge::services::printer::PrinterItem& item) {
    showBanner(QStringLiteral("Menghubungkan Virtual USB %1...").arg(item.product));
    const QString hostName = QHostInfo::localHostName();
    std::thread([this, item, hostName]() {
        QString busId;
        QString err;
        const bool ok = usbService_->attachVirtualUsb(item.id, hostName, busId, err);
        QMetaObject::invokeMethod(this, [this, ok, busId, err]() {
            if (!ok) {
                showBanner(err, true);
                return;
            }
            showBanner(QStringLiteral("Virtual USB terpasang: %1").arg(busId));
        }, Qt::QueuedConnection);
    }).detach();
}

void TrayWindow::onDetachUsb(const printedge::services::printer::PrinterItem& item) {
    showBanner(QStringLiteral("Melepas Virtual USB %1...").arg(item.product));
    std::thread([this, item]() {
        QString err;
        const bool ok = usbService_->detachVirtualUsb(item.id, err);
        QMetaObject::invokeMethod(this, [this, item, ok, err]() {
            if (!ok) {
                showBanner(err, true);
                return;
            }
            showBanner(QStringLiteral("Virtual USB dilepas: %1").arg(item.product));
        }, Qt::QueuedConnection);
    }).detach();
}

void TrayWindow::onAddNetworkPrinter(const printedge::services::printer::PrinterItem& item) {
    const QString name = item.alias.isEmpty() ? item.product : item.alias;
    const bool currentlyInstalled = installedPrinters_.contains(item.id);
    showBanner(currentlyInstalled
        ? QStringLiteral("Melepas printer jaringan %1...").arg(name)
        : QStringLiteral("Mendaftarkan printer jaringan %1...").arg(name));

    std::thread([this, item, name, currentlyInstalled]() {
        QString err;
        const bool ok = currentlyInstalled
            ? printerService_->unregisterNetworkPrinter(item, err)
            : printerService_->registerNetworkPrinter(item, err);
        QMetaObject::invokeMethod(this, [this, item, name, currentlyInstalled, ok, err]() {
            if (!ok) {
                showBanner(err, true);
                return;
            }
            if (currentlyInstalled) {
                installedPrinters_.remove(item.id);
                printersPage_->setInstalledPrinters(installedPrinters_);
                printerDetailPage_->setInstalled(false);
                showBanner(QStringLiteral("Printer jaringan dilepas dari OS: %1").arg(name));
            } else {
                installedPrinters_.insert(item.id);
                printersPage_->setInstalledPrinters(installedPrinters_);
                printerDetailPage_->setInstalled(true);
                showBanner(QStringLiteral("Printer jaringan terdaftar di OS: %1").arg(name));
            }
        }, Qt::QueuedConnection);
    }).detach();
}

void TrayWindow::onTestPrint(const printedge::services::printer::PrinterItem& item) {
    showBanner(QStringLiteral("Mengirim test print ke %1...").arg(item.product));
    std::thread([this, item]() {
        QString err;
        const bool ok = printerService_->sendTestPrint(item.id, err);
        QMetaObject::invokeMethod(this, [this, item, ok, err]() {
            if (!ok) {
                showBanner(err, true);
                return;
            }
            showBanner(QStringLiteral("Test print terkirim ke %1").arg(item.product));
            if (item.id == QStringLiteral("virtual:pdf:001") && stack_->currentIndex() == 4) {
                std::thread([this]() {
                    QVector<printedge::services::printer::PdfOutputItem> pdfs;
                    QString pdfErr;
                    printerService_->listPdfOutputs(pdfs, pdfErr);
                    QMetaObject::invokeMethod(this, [this, pdfs]() {
                        if (printerDetailPage_->currentPrinterId() == QStringLiteral("virtual:pdf:001")) {
                            printerDetailPage_->setPdfOutputs(pdfs);
                        }
                    }, Qt::QueuedConnection);
                }).detach();
            }
        }, Qt::QueuedConnection);
    }).detach();
}

} // namespace printedge::ui
