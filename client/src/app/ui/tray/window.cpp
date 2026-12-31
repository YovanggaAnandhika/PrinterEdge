#include "app/ui/tray/window.hpp"
#include "app/ui/theme/icons.hpp"
#include "app/ui/theme/style.hpp"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QHostInfo>
#include <QMenu>
#include <QShortcut>
#include <QStyle>
#include <QVBoxLayout>
#include <algorithm>

namespace printedge::ui {

TrayWindow::TrayWindow(QWidget* parent)
    : QMainWindow(parent),
      scanner_(new printedge::core::scan::Scanner(this)),
      authService_(new printedge::services::auth::AuthService(&channel_, this)),
      printerService_(new printedge::services::printer::PrinterService(&channel_, this)),
      logService_(new printedge::services::logs::LogService(&channel_, this)),
      usbService_(new printedge::services::usb::UsbService(&channel_, this)),
      adminService_(new printedge::services::admin::AdminService(&channel_, this)),
      trayIcon_(new QSystemTrayIcon(this)) {
    setWindowTitle(QStringLiteral("PrintEdge"));
    resize(900, 560);
    setStyleSheet(theme::appStyleSheet());

    rootStack_ = new QStackedWidget(this);
    rootStack_->setObjectName(QStringLiteral("RootShell"));

    // Root Index 0: Halaman Connect + Halaman PIN + Seeder
    authPage_ = new pages::AuthPage(rootStack_);
    rootStack_->addWidget(authPage_);

    // Root Index 1: Main Shell (Sidebar + Printer / Konfigurasi)
    auto* shell = new QWidget(rootStack_);
    shell->setObjectName(QStringLiteral("RootShell"));
    auto* root = new QHBoxLayout(shell);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* sidebar = new QFrame(shell);
    sidebar->setObjectName(QStringLiteral("Sidebar"));
    sidebar->setFixedWidth(220);
    auto* sideLay = new QVBoxLayout(sidebar);
    sideLay->setContentsMargins(0, 0, 0, 0);
    sideLay->setSpacing(0);

    auto* sideBody = new QWidget(sidebar);
    auto* bodyLay = new QVBoxLayout(sideBody);
    bodyLay->setContentsMargins(16, 22, 16, 16);
    bodyLay->setSpacing(8);

    auto* brand = new QLabel(QStringLiteral("PrintEdge"), sideBody);
    brand->setObjectName(QStringLiteral("BrandTitle"));
    auto* brandSub = new QLabel(QStringLiteral("Print Server"), sideBody);
    brandSub->setObjectName(QStringLiteral("BrandSub"));
    bodyLay->addWidget(brand);
    bodyLay->addWidget(brandSub);
    bodyLay->addSpacing(14);

    auto* navGroup = new QButtonGroup(this);
    navGroup->setExclusive(true);

    auto makeNav = [&](const QString& text, theme::IconKind kind, int idx) {
        auto* btn = new QPushButton(text, sideBody);
        btn->setObjectName(QStringLiteral("NavBtn"));
        btn->setCheckable(true);
        btn->setIcon(theme::makeIcon(kind, QColor(QStringLiteral("#475569"))));
        btn->setIconSize(QSize(16, 16));
        navGroup->addButton(btn, idx);
        bodyLay->addWidget(btn);
        return btn;
    };

    navPrinters_ = makeNav(QStringLiteral("  Printer"), theme::IconKind::Printer, 0);
    navConfig_ = makeNav(QStringLiteral("  Konfigurasi"), theme::IconKind::Config, 1);
    navPrinters_->setChecked(true);
    bodyLay->addStretch();
    sideLay->addWidget(sideBody, 1);

    // Clean flat footer (no card/border)
    auto* footLay = new QHBoxLayout();
    footLay->setContentsMargins(16, 8, 16, 16);
    footLay->setSpacing(10);

    avatarLabel_ = new QLabel(QStringLiteral("U"), sidebar);
    avatarLabel_->setObjectName(QStringLiteral("Avatar"));
    avatarLabel_->setFixedSize(30, 30);
    avatarLabel_->setAlignment(Qt::AlignCenter);

    auto* userCol = new QVBoxLayout();
    userCol->setSpacing(0);
    userRoleLabel_ = new QLabel(QStringLiteral("User"), sidebar);
    userRoleLabel_->setObjectName(QStringLiteral("CardTitle"));
    userHostLabel_ = new QLabel(QStringLiteral("Offline"), sidebar);
    userHostLabel_->setObjectName(QStringLiteral("BrandSub"));
    userCol->addWidget(userRoleLabel_);
    userCol->addWidget(userHostLabel_);

    auto* logoutBtn = new QPushButton(sidebar);
    logoutBtn->setObjectName(QStringLiteral("IconBtn"));
    logoutBtn->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
    logoutBtn->setIcon(theme::makeIcon(theme::IconKind::Logout, QColor(QStringLiteral("#64748B"))));
    logoutBtn->setIconSize(QSize(16, 16));
    logoutBtn->setToolTip(QStringLiteral("Logout"));
    connect(logoutBtn, &QPushButton::clicked, this, &TrayWindow::onDisconnectClicked);

    footLay->addWidget(avatarLabel_);
    footLay->addLayout(userCol, 1);
    footLay->addWidget(logoutBtn);
    sideLay->addLayout(footLay);

    stack_ = new QStackedWidget(shell);
    printersPage_ = new pages::PrintersPage(stack_);
    configPage_ = new pages::ConfigPage(authService_, logService_, adminService_, stack_);

    stack_->addWidget(printersPage_);
    stack_->addWidget(configPage_);

    root->addWidget(sidebar);
    root->addWidget(stack_, 1);
    rootStack_->addWidget(shell);

    setCentralWidget(rootStack_);

    trayIcon_->setIcon(style()->standardIcon(QStyle::SP_DriveNetIcon));
    auto* trayMenu = new QMenu(this);
    trayMenu->addAction(QStringLiteral("Buka PrintEdge"), this, &QWidget::showNormal);
    trayMenu->addAction(QStringLiteral("Keluar"), qApp, &QCoreApplication::quit);
    trayIcon_->setContextMenu(trayMenu);
    trayIcon_->show();

    connect(navGroup, &QButtonGroup::idClicked, this, &TrayWindow::switchPage);
    connect(scanner_, &printedge::core::scan::Scanner::serverDiscovered,
            authPage_, &pages::AuthPage::upsertServer);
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

    connect(printersPage_, &pages::PrintersPage::attachUsbRequested, this, &TrayWindow::onAttachUsb);
    connect(printersPage_, &pages::PrintersPage::detachUsbRequested, this, &TrayWindow::onDetachUsb);
    connect(printersPage_, &pages::PrintersPage::addNetworkRequested, this, &TrayWindow::onAddNetworkPrinter);
    connect(printersPage_, &pages::PrintersPage::testPrintRequested, this, &TrayWindow::onTestPrint);

    scanner_->start();

    auto* escShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), shell);
    escShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(escShortcut, &QShortcut::activated, this, [this]() {
        if (rootStack_->currentIndex() != 1) return;
        if (stack_->currentIndex() == 1) {
            navPrinters_->setChecked(true);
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
    if (trayIcon_) {
        trayIcon_->hide();
    }
}

void TrayWindow::switchPage(int index) {
    stack_->setCurrentIndex(index);
    if (index == 1) {
        configPage_->refresh(printers_);
    }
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

void TrayWindow::onLoginRequested(const QString& host, quint16 port, const QString& username, const QString& pin) {
    printerService_->stopWatch();
    printers_.clear();
    printersPage_->setPrinters(printers_);
    authService_->connectTo(host, port);

    QString err;
    if (!authService_->login(username, pin, QHostInfo::localHostName(), err)) {
        authPage_->setPinError(QStringLiteral("PIN salah atau server tidak merespons."));
        return;
    }

    const QString roleStr = authService_->isAdmin() ? QStringLiteral("Admin") : QStringLiteral("User");
    avatarLabel_->setText(username.left(1).toUpper());
    userRoleLabel_->setText(roleStr);
    userHostLabel_->setText(host);
    printersPage_->setServerContext(QStringLiteral("%1:%2 · %3").arg(host).arg(port).arg(roleStr));

    printerService_->startWatch();
    navPrinters_->setChecked(true);
    switchPage(0);
    rootStack_->setCurrentIndex(1);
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
    authPage_->resetToConnect();
    rootStack_->setCurrentIndex(0);
}

void TrayWindow::onPrinterConnected(const printedge::services::printer::PrinterItem& item) {
    for (auto& p : printers_) {
        if (p.id == item.id) {
            p = item;
            printersPage_->setPrinters(printers_);
            return;
        }
    }
    printers_.append(item);
    printersPage_->setPrinters(printers_);
}

void TrayWindow::onPrinterDisconnected(const QString& printerId) {
    printers_.erase(
        std::remove_if(printers_.begin(), printers_.end(),
                       [&](const auto& p) { return p.id == printerId; }),
        printers_.end());
    printersPage_->setPrinters(printers_);
}

void TrayWindow::onPrinterUpdated(const printedge::services::printer::PrinterItem& item) {
    onPrinterConnected(item);
}

void TrayWindow::onAttachUsb(const printedge::services::printer::PrinterItem& item) {
    QString busId;
    QString err;
    if (!usbService_->attachVirtualUsb(item.id, QHostInfo::localHostName(), busId, err)) {
        printersPage_->setFeedback(err, true);
        return;
    }
    printersPage_->setFeedback(QStringLiteral("Virtual USB terpasang: %1").arg(busId));
}

void TrayWindow::onDetachUsb(const printedge::services::printer::PrinterItem& item) {
    QString err;
    if (!usbService_->detachVirtualUsb(item.id, err)) {
        printersPage_->setFeedback(err, true);
        return;
    }
    printersPage_->setFeedback(QStringLiteral("Virtual USB dilepas: %1").arg(item.product));
}

void TrayWindow::onAddNetworkPrinter(const printedge::services::printer::PrinterItem& item) {
    QString err;
    if (!printerService_->registerNetworkPrinter(item, err)) {
        printersPage_->setFeedback(err, true);
        return;
    }
    const QString name = item.alias.isEmpty() ? item.product : item.alias;
    printersPage_->setFeedback(QStringLiteral("Printer jaringan terdaftar di OS: %1").arg(name));
}

void TrayWindow::onTestPrint(const printedge::services::printer::PrinterItem& item) {
    QString err;
    if (!printerService_->sendTestPrint(item.id, err)) {
        printersPage_->setFeedback(err, true);
        return;
    }
    printersPage_->setFeedback(QStringLiteral("Test print terkirim ke %1").arg(item.product));
}

} // namespace printedge::ui
