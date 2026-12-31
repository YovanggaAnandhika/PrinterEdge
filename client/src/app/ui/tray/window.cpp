#include "app/ui/tray/window.hpp"
#include "app/ui/theme/icons.hpp"
#include "app/ui/theme/style.hpp"
#include <QSettings>

#include <QCloseEvent>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QFrame>
#include <QHBoxLayout>
#include <QHostInfo>
#include <QMenu>
#include <QShortcut>
#include <QSplitter>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

namespace printedge::ui {

TrayWindow::TrayWindow(QWidget *parent)
    : QMainWindow(parent), scanner_(new printedge::core::scan::Scanner(this)),
      authService_(new printedge::services::auth::AuthService(&channel_, this)),
      printerService_(
          new printedge::services::printer::PrinterService(&channel_, this)),
      logService_(new printedge::services::logs::LogService(&channel_, this)),
      usbService_(new printedge::services::usb::UsbService(&channel_, this)),
      adminService_(
          new printedge::services::admin::AdminService(&channel_, this)),
      trayIcon_(new QSystemTrayIcon(this)) {
  setWindowTitle(QStringLiteral("PrintEdge"));
  resize(900, 560);
  setStyleSheet(theme::appStyleSheet());

  auto makeAppFooter = [](QWidget *parent) -> QFrame * {
    auto *footer = new QFrame(parent);
    footer->setObjectName(QStringLiteral("AppFooter"));
    footer->setFixedHeight(44);
    footer->setStyleSheet(QStringLiteral(
        "QFrame#AppFooter { background-color: #FFFFFF; border: none; "
        "border-top: 1px solid #E2E8F0; border-radius: 0px; }"));
    auto *footLay = new QHBoxLayout(footer);
    footLay->setContentsMargins(24, 0, 24, 0);
    footLay->setSpacing(12);

    auto *verLbl = new QLabel(QStringLiteral("PrintEdge v0.1.0"), footer);
    verLbl->setStyleSheet(
        QStringLiteral("background: transparent; border: none; color: #64748B; "
                       "font-size: 12px; font-weight: 500;"));

    auto *authorBtn =
        new QPushButton(QStringLiteral("By Yovangga Anandhika"), footer);
    authorBtn->setCursor(Qt::PointingHandCursor);
    authorBtn->setToolTip(
        QStringLiteral("https://github.com/YovanggaAnandhika"));
    authorBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; color: #475569; "
        "font-size: 12px; font-weight: 600; padding: 4px 0px; }"
        "QPushButton:hover { color: #2563EB; }"));
    QObject::connect(authorBtn, &QPushButton::clicked, footer, []() {
      QDesktopServices::openUrl(
          QUrl(QStringLiteral("https://github.com/YovanggaAnandhika")));
    });

    footLay->addWidget(verLbl);
    footLay->addStretch();
    footLay->addWidget(authorBtn);
    return footer;
  };

  rootStack_ = new QStackedWidget(this);
  rootStack_->setObjectName(QStringLiteral("RootShell"));

  auto *authContainer = new QWidget(rootStack_);
  auto *authLay = new QVBoxLayout(authContainer);
  authLay->setContentsMargins(0, 0, 0, 0);
  authLay->setSpacing(0);
  authPage_ = new pages::AuthPage(authContainer);
  authLay->addWidget(authPage_, 1);
  authLay->addWidget(makeAppFooter(authContainer));
  rootStack_->addWidget(authContainer);

  auto *shell = new QWidget(rootStack_);
  shell->setObjectName(QStringLiteral("RootShell"));
  auto *root = new QHBoxLayout(shell);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(0);

  auto *splitter = new QSplitter(Qt::Horizontal, shell);
  splitter->setHandleWidth(3);
  splitter->setChildrenCollapsible(false);
  splitter->setStyleSheet(
      QStringLiteral("QSplitter::handle { background-color: #E2E8F0; }"
                     "QSplitter::handle:hover { background-color: #94A3B8; }"));

  // Sidebar (draggable, proportional, collapses to icon-only)
  auto *sidebar = new QFrame(splitter);
  sidebar->setObjectName(QStringLiteral("Sidebar"));
  sidebar->setMinimumWidth(64);
  sidebar->setMaximumWidth(260);
  auto *sideLay = new QVBoxLayout(sidebar);
  sideLay->setContentsMargins(0, 0, 0, 0);
  sideLay->setSpacing(0);

  auto *brandBox = new QFrame(sidebar);
  brandBox->setObjectName(QStringLiteral("BrandBox"));
  brandBox->setFixedHeight(64);
  brandBox->setStyleSheet(
      QStringLiteral("QFrame#BrandBox { border: none; border-bottom: 1px solid "
                     "#E2E8F0; background: #FFFFFF; }"));
  auto *brandLay = new QVBoxLayout(brandBox);
  brandLay->setContentsMargins(16, 0, 16, 0);
  brandLay->setAlignment(Qt::AlignVCenter);
  brandLay->setSpacing(2);
  brandTitle_ = new QLabel(QStringLiteral("Printer Edge"), brandBox);
  brandTitle_->setObjectName(QStringLiteral("BrandTitle"));
  brandSub_ = new QLabel(QStringLiteral("Print Server"), brandBox);
  brandSub_->setObjectName(QStringLiteral("BrandSub"));
  brandLay->addWidget(brandTitle_);
  brandLay->addWidget(brandSub_);
  sideLay->addWidget(brandBox);

  navGroup_ = new QButtonGroup(this);
  navGroup_->setExclusive(true);

  auto *sidebarTextWidgets = new QVector<QWidget *>();
  struct NavItemRef {
    QHBoxLayout *row = nullptr;
    QLabel *ico = nullptr;
    theme::IconKind kind;
  };
  auto *navItems = new QVector<NavItemRef>();

  auto makeGroupTitle = [&](const QString &text) {
    auto *lbl = new QLabel(text.toUpper(), sidebar);
    lbl->setStyleSheet(QStringLiteral(
        "font-size: 10px; font-weight: 700; color: #94A3B8; letter-spacing: "
        "0.8px; "
        "padding: 14px 18px 6px 18px; border-bottom: 1px solid #F1F5F9;"));
    sideLay->addWidget(lbl);
    sidebarTextWidgets->append(lbl);
  };

  auto makeNav = [&](const QString &title, const QString &subtitle,
                     theme::IconKind kind, int idx) {
    auto *btn = new QPushButton(sidebar);
    btn->setObjectName(QStringLiteral("NavBtn"));
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedHeight(54);
    btn->setToolTip(title);

    auto *row = new QHBoxLayout(btn);
    row->setContentsMargins(16, 10, 14, 10);
    row->setSpacing(12);

    auto *ico = new QLabel(btn);
    ico->setAttribute(Qt::WA_TransparentForMouseEvents);
    ico->setAlignment(Qt::AlignCenter);
    ico->setPixmap(theme::makeIcon(kind, QColor(QStringLiteral("#475569")))
                       .pixmap(18, 18));

    auto *textCol = new QVBoxLayout();
    textCol->setSpacing(2);
    auto *titleLbl = new QLabel(title.toUpper(), btn);
    titleLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    titleLbl->setStyleSheet(
        QStringLiteral("font-size: 12px; font-weight: 700; color: #0F172A; "
                       "letter-spacing: 0.5px;"));
    auto *subLbl = new QLabel(subtitle, btn);
    subLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    subLbl->setStyleSheet(QStringLiteral("font-size: 11px; color: #64748B;"));

    textCol->addWidget(titleLbl);
    textCol->addWidget(subLbl);

    row->addWidget(ico);
    row->addLayout(textCol, 1);

    sidebarTextWidgets->append(titleLbl);
    sidebarTextWidgets->append(subLbl);
    navItems->append(NavItemRef{row, ico, kind});

    navGroup_->addButton(btn, idx);
    sideLay->addWidget(btn);
    return btn;
  };

  makeGroupTitle(QStringLiteral("UTAMA"));
  navPrinters_ =
      makeNav(QStringLiteral("PRINTER"), QStringLiteral("Perangkat & Antrian"),
              theme::IconKind::Printer, 0);

  makeGroupTitle(QStringLiteral("PENGATURAN"));
  navConfig_ =
      makeNav(QStringLiteral("KONFIGURASI"),
              QStringLiteral("Server & Database"), theme::IconKind::Config, 1);
  navAccounts_ =
      makeNav(QStringLiteral("AKUN"), QStringLiteral("Manajemen Pengguna"),
              theme::IconKind::Key, 2);

  navPrinters_->setChecked(true);
  sideLay->addStretch();

  // Right Pane: Global Header (Breadcrumb + Top-Right Profile Avatar) + Content
  // Stack
  auto *rightPane = new QWidget(shell);
  auto *rightLay = new QVBoxLayout(rightPane);
  rightLay->setContentsMargins(0, 0, 0, 0);
  rightLay->setSpacing(0);

  auto *globalHeader = new QFrame(rightPane);
  globalHeader->setObjectName(QStringLiteral("TopBar"));
  globalHeader->setFixedHeight(64);
  auto *ghLay = new QHBoxLayout(globalHeader);
  ghLay->setContentsMargins(28, 0, 28, 0);
  ghLay->setSpacing(12);

  breadcrumbLabel_ = new QLabel(QStringLiteral("PrintEdge-STB"), globalHeader);
  breadcrumbLabel_->setStyleSheet(
      QStringLiteral("font-size: 14px; font-weight: 600; color: #0F172A;"));

  auto *userInfoCol = new QVBoxLayout();
  userInfoCol->setContentsMargins(0, 0, 0, 0);
  userInfoCol->setSpacing(2);
  userInfoCol->setAlignment(Qt::AlignVCenter);
  headerUserLabel_ = new QLabel(QStringLiteral("user"), globalHeader);
  headerUserLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  headerUserLabel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  headerUserLabel_->setStyleSheet(
      QStringLiteral("font-size: 13px; font-weight: 600; color: #0F172A;"));
  headerRoleLabel_ = new QLabel(QStringLiteral("User"), globalHeader);
  headerRoleLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  headerRoleLabel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  headerRoleLabel_->setStyleSheet(
      QStringLiteral("font-size: 11px; color: #64748B;"));
  userInfoCol->addWidget(headerUserLabel_);
  userInfoCol->addWidget(headerRoleLabel_);

  avatarBtn_ = new QPushButton(QStringLiteral("U"), globalHeader);
  avatarBtn_->setFixedSize(34, 34);
  avatarBtn_->setCursor(Qt::PointingHandCursor);
  avatarBtn_->setToolTip(QStringLiteral("Profil"));
  avatarBtn_->setStyleSheet(
      QStringLiteral("QPushButton { background-color: #EFF6FF; color: #1D4ED8; "
                     "border: 1px solid #BFDBFE; "
                     "border-radius: 17px; font-size: 13px; font-weight: 700; }"
                     "QPushButton:hover { background-color: #DBEAFE; }"));
  connect(avatarBtn_, &QPushButton::clicked, this,
          &TrayWindow::onProfileAnchorClicked);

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
  configPage_ =
      new pages::ConfigPage(authService_, logService_, adminService_, stack_);
  accountsPage_ = new pages::AccountsPage(authService_, stack_);
  profilePage_ = new pages::ProfilePage(authService_, stack_);
  printerDetailPage_ = new pages::PrinterDetailPage(stack_);

  stack_->addWidget(printersPage_);      // 0
  stack_->addWidget(configPage_);        // 1
  stack_->addWidget(accountsPage_);      // 2
  stack_->addWidget(profilePage_);       // 3
  stack_->addWidget(printerDetailPage_); // 4

  rightLay->addWidget(stack_, 1);
  rightLay->addWidget(makeAppFooter(rightPane));

  splitter->addWidget(sidebar);
  splitter->addWidget(rightPane);
  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  splitter->setSizes({196, 704});

  connect(splitter, &QSplitter::splitterMoved, this,
          [this, sidebar, sidebarTextWidgets, navItems](int, int) {
            const bool compact = sidebar->width() < 130;
            brandTitle_->setText(compact ? QStringLiteral("PE")
                                         : QStringLiteral("Printer Edge"));
            brandTitle_->setAlignment(compact ? Qt::AlignCenter
                                              : Qt::AlignLeft);
            brandSub_->setVisible(!compact);
            for (QWidget *w : *sidebarTextWidgets) {
              w->setVisible(!compact);
            }
            for (const auto &item : *navItems) {
              item.row->setContentsMargins(compact ? 0 : 16, 10,
                                           compact ? 0 : 14, 10);
              item.row->setSpacing(compact ? 0 : 12);
              item.row->setStretch(0, compact ? 1 : 0);
              item.row->setStretch(1, compact ? 0 : 1);
              const int sz = compact ? 24 : 18;
              item.ico->setPixmap(
                  theme::makeIcon(item.kind, QColor(QStringLiteral("#475569")))
                      .pixmap(sz, sz));
            }
          });

  root->addWidget(splitter, 1);
  rootStack_->addWidget(shell);

  setCentralWidget(rootStack_);

  trayIcon_->setIcon(style()->standardIcon(QStyle::SP_DriveNetIcon));
  auto *trayMenu = new QMenu(this);
  trayMenu->addAction(QStringLiteral("Buka PrintEdge"), this,
                      &QWidget::showNormal);
  trayMenu->addAction(QStringLiteral("Keluar"), qApp, &QCoreApplication::quit);
  trayIcon_->setContextMenu(trayMenu);
  trayIcon_->show();

  connect(navGroup_, &QButtonGroup::idClicked, this, &TrayWindow::switchPage);
  connect(scanner_, &printedge::core::scan::Scanner::serverDiscovered,
          authPage_, &pages::AuthPage::upsertServer);
  connect(authPage_, &pages::AuthPage::scanRequested, scanner_,
          &printedge::core::scan::Scanner::scanNow);
  connect(authPage_, &pages::AuthPage::checkUsernameRequested, this,
          &TrayWindow::onCheckUsernameRequested);
  connect(authPage_, &pages::AuthPage::loginRequested, this,
          &TrayWindow::onLoginRequested);
  connect(authPage_, &pages::AuthPage::seederRequested, this,
          &TrayWindow::onSeederRequested);

  connect(printerService_,
          &printedge::services::printer::PrinterService::printerConnected, this,
          &TrayWindow::onPrinterConnected, Qt::QueuedConnection);
  connect(printerService_,
          &printedge::services::printer::PrinterService::printerDisconnected,
          this, &TrayWindow::onPrinterDisconnected, Qt::QueuedConnection);
  connect(printerService_,
          &printedge::services::printer::PrinterService::printerUpdated, this,
          &TrayWindow::onPrinterUpdated, Qt::QueuedConnection);

  connect(printersPage_, &pages::PrintersPage::printerSelected, this,
          &TrayWindow::openPrinterDetail);
  connect(printersPage_, &pages::PrintersPage::attachUsbRequested, this,
          &TrayWindow::onAttachUsb);
  connect(printersPage_, &pages::PrintersPage::detachUsbRequested, this,
          &TrayWindow::onDetachUsb);
  connect(printersPage_, &pages::PrintersPage::addNetworkRequested, this,
          &TrayWindow::onAddNetworkPrinter);
  connect(printersPage_, &pages::PrintersPage::testPrintRequested, this,
          &TrayWindow::onTestPrint);

  connect(printerDetailPage_, &pages::PrinterDetailPage::backRequested, this,
          [this]() {
            navPrinters_->setChecked(true);
            switchPage(0);
          });
  connect(printerDetailPage_, &pages::PrinterDetailPage::attachUsbRequested,
          this, &TrayWindow::onAttachUsb);
  connect(printerDetailPage_, &pages::PrinterDetailPage::detachUsbRequested,
          this, &TrayWindow::onDetachUsb);
  connect(printerDetailPage_, &pages::PrinterDetailPage::addNetworkRequested,
          this, &TrayWindow::onAddNetworkPrinter);
  connect(printerDetailPage_, &pages::PrinterDetailPage::testPrintRequested,
          this, &TrayWindow::onTestPrint);

  connect(configPage_, &pages::ConfigPage::viewPrinterRequested, this,
          [this](const printedge::services::printer::PrinterItem &item) {
            navPrinters_->setChecked(true);
            openPrinterDetail(item);
          });

  scanner_->start();
  tryRestoreSession();

  auto *escShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), shell);
  escShortcut->setContext(Qt::WidgetWithChildrenShortcut);
  connect(escShortcut, &QShortcut::activated, this, [this]() {
    if (rootStack_->currentIndex() != 1)
      return;
    if (stack_->currentIndex() == 1 && configPage_->isInRuleEdit()) {
      configPage_->backToTabs();
    } else if (stack_->currentIndex() == 2 && accountsPage_->isInForm()) {
      accountsPage_->backToList();
    } else if (stack_->currentIndex() != 0) {
      navPrinters_->setChecked(true);
      switchPage(0);
    } else {
      onDisconnectClicked();
    }
  });
}

void TrayWindow::closeEvent(QCloseEvent *event) {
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

void TrayWindow::showBanner(const QString &message, bool isError) {
  if (message.isEmpty()) {
    feedbackBanner_->setVisible(false);
    return;
  }
  feedbackBanner_->setStyleSheet(
      isError
          ? QStringLiteral(
                "background-color: #FEF2F2; color: #DC2626; font-size: 12px; "
                "font-weight: 500; border-bottom: 1px solid #FECACA;")
          : QStringLiteral(
                "background-color: #ECFDF5; color: #047857; font-size: 12px; "
                "font-weight: 500; border-bottom: 1px solid #A7F3D0;"));
  feedbackBanner_->setText(message);
  feedbackBanner_->setVisible(true);
}

void TrayWindow::openPrinterDetail(
    const printedge::services::printer::PrinterItem &item) {
  feedbackBanner_->setVisible(false);
  printerDetailPage_->setPrinter(item);
  printerDetailPage_->setInstalled(installedPrinters_.contains(item.id));
  stack_->setCurrentIndex(4);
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
      "QMenu { background-color: #FFFFFF; border: 1px solid #E2E8F0; "
      "border-radius: 0px; padding: 0px; }"
      "QMenu::item { padding: 10px 20px 10px 14px; border-radius: 0px; color: "
      "#0F172A; font-size: 13px; }"
      "QMenu::item:selected { background-color: #EFF6FF; color: #1D4ED8; }"
      "QMenu::separator { height: 1px; background-color: #E2E8F0; margin: 0px; "
      "}"));

  menu.addAction(theme::makeIcon(theme::IconKind::Key),
                 QStringLiteral("Profil && Ganti PIN"), this, [this]() {
                   navGroup_->setExclusive(false);
                   navPrinters_->setChecked(false);
                   navConfig_->setChecked(false);
                   navAccounts_->setChecked(false);
                   navGroup_->setExclusive(true);
                   switchPage(3);
                 });

  menu.addSeparator();
  menu.addAction(theme::makeIcon(theme::IconKind::Logout,
                                 QColor(QStringLiteral("#DC2626"))),
                 QStringLiteral("Logout"), this,
                 &TrayWindow::onDisconnectClicked);

  const QPoint pos = avatarBtn_->mapToGlobal(QPoint(
      avatarBtn_->width() - menu.sizeHint().width(), avatarBtn_->height() + 6));
  menu.exec(pos);
}

void TrayWindow::onCheckUsernameRequested(const QString &host, quint16 port,
                                          const QString &username) {
  authService_->connectTo(host, port);
  bool exists = false;
  QString err;
  if (!authService_->checkUsername(username, exists, err)) {
    authPage_->setUsernameError(
        QStringLiteral("Gagal terhubung ke server: %1").arg(err));
    return;
  }
  if (!exists) {
    authPage_->setUsernameError(QStringLiteral("Username tidak ditemukan."));
    return;
  }
  authPage_->proceedToPinStep();
}

void TrayWindow::enterShell(const QString &serverName,
                            const QString &username) {
  const QString roleStr = authService_->isAdmin()
                              ? QStringLiteral("Administrator")
                              : QStringLiteral("User");
  brandTitle_->setText(QStringLiteral("Printer Edge"));
  brandSub_->setText(QStringLiteral("Print Server"));
  const QString hostLabel = serverName.isEmpty() ? channel_.host() : serverName;
  breadcrumbLabel_->setText(hostLabel);
  headerUserLabel_->setText(username);
  headerRoleLabel_->setText(roleStr);
  avatarBtn_->setText(username.left(1).toUpper());

  printerService_->startWatch();
  navPrinters_->setChecked(true);
  switchPage(0);
  rootStack_->setCurrentIndex(1);
}

void TrayWindow::tryRestoreSession() {
  QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
  const QString host =
      settings.value(QStringLiteral("session/host")).toString();
  const quint16 port = static_cast<quint16>(
      settings.value(QStringLiteral("session/port"), 0).toUInt());
  const QString serverName =
      settings.value(QStringLiteral("session/serverName")).toString();
  const QString username =
      settings.value(QStringLiteral("session/username")).toString();
  const QString token =
      settings.value(QStringLiteral("session/token")).toString();
  if (host.isEmpty() || port == 0 || username.isEmpty() || token.isEmpty()) {
    return;
  }
  if (authService_->restoreSession(host, port, token, username)) {
    enterShell(serverName, username);
  } else {
    settings.remove(QStringLiteral("session"));
  }
}

void TrayWindow::onLoginRequested(const QString &host, quint16 port,
                                  const QString &serverName,
                                  const QString &username, const QString &pin) {
  printerService_->stopWatch();
  printers_.clear();
  printersPage_->setPrinters(printers_);
  authService_->connectTo(host, port);

  QString err;
  if (!authService_->login(username, pin, QHostInfo::localHostName(), err)) {
    authPage_->setPinError(
        QStringLiteral("PIN salah atau server tidak merespons."));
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

void TrayWindow::onSeederRequested(const QString &host, quint16 port,
                                   const QString &adminPin, bool demo) {
  authService_->connectTo(host, port);
  QString err;
  if (!authService_->login(QStringLiteral("admin"), adminPin,
                           QHostInfo::localHostName(), err)) {
    authPage_->setSeederFeedback(
        QStringLiteral("Seeder gagal: PIN Admin salah."), true);
    return;
  }
  if (!authService_->isAdmin()) {
    authPage_->setSeederFeedback(QStringLiteral("Seeder memerlukan PIN Admin."),
                                 true);
    return;
  }
  if (!adminService_->runSeed(demo, err)) {
    authPage_->setSeederFeedback(err, true);
    return;
  }
  authPage_->setSeederFeedback(
      demo ? QStringLiteral("Seeder Demo berhasil dijalankan.")
           : QStringLiteral("Seeder Dasar berhasil dijalankan."));
}

void TrayWindow::onDisconnectClicked() {
  printerService_->stopWatch();
  printers_.clear();
  printersPage_->setPrinters(printers_);
  QSettings(QStringLiteral("PrintEdge"), QStringLiteral("Client"))
      .remove(QStringLiteral("session"));
  authPage_->resetToConnect();
  rootStack_->setCurrentIndex(0);
}

void TrayWindow::onPrinterConnected(
    const printedge::services::printer::PrinterItem &item) {
  for (auto &p : printers_) {
    if (p.id == item.id) {
      p = item;
      printersPage_->setPrinters(printers_);
      if (stack_->currentIndex() == 4 &&
          printerDetailPage_->currentPrinterId() == item.id) {
        printerDetailPage_->setPrinter(item);
      }
      return;
    }
  }
  printers_.append(item);
  printersPage_->setPrinters(printers_);
}

void TrayWindow::onPrinterDisconnected(const QString &printerId) {
  printers_.erase(
      std::remove_if(printers_.begin(), printers_.end(),
                     [&](const auto &p) { return p.id == printerId; }),
      printers_.end());
  printersPage_->setPrinters(printers_);
  if (stack_->currentIndex() == 4 &&
      printerDetailPage_->currentPrinterId() == printerId) {
    navPrinters_->setChecked(true);
    switchPage(0);
  }
}

void TrayWindow::onPrinterUpdated(
    const printedge::services::printer::PrinterItem &item) {
  onPrinterConnected(item);
}

void TrayWindow::onAttachUsb(
    const printedge::services::printer::PrinterItem &item) {
  QString busId;
  QString err;
  if (!usbService_->attachVirtualUsb(item.id, QHostInfo::localHostName(), busId,
                                     err)) {
    showBanner(err, true);
    return;
  }
  showBanner(QStringLiteral("Virtual USB terpasang: %1").arg(busId));
}

void TrayWindow::onDetachUsb(
    const printedge::services::printer::PrinterItem &item) {
  QString err;
  if (!usbService_->detachVirtualUsb(item.id, err)) {
    showBanner(err, true);
    return;
  }
  showBanner(QStringLiteral("Virtual USB dilepas: %1").arg(item.product));
}

void TrayWindow::onAddNetworkPrinter(
    const printedge::services::printer::PrinterItem &item) {
  QString err;
  const QString name = item.alias.isEmpty() ? item.product : item.alias;
  if (installedPrinters_.contains(item.id)) {
    if (!printerService_->unregisterNetworkPrinter(item, err)) {
      showBanner(err, true);
      return;
    }
    installedPrinters_.remove(item.id);
    printersPage_->setInstalledPrinters(installedPrinters_);
    printerDetailPage_->setInstalled(false);
    showBanner(
        QStringLiteral("Printer jaringan dilepas dari OS: %1").arg(name));
    return;
  }

  if (!printerService_->registerNetworkPrinter(item, err)) {
    showBanner(err, true);
    return;
  }
  installedPrinters_.insert(item.id);
  printersPage_->setInstalledPrinters(installedPrinters_);
  printerDetailPage_->setInstalled(true);
  showBanner(QStringLiteral("Printer jaringan terdaftar di OS: %1").arg(name));
}

void TrayWindow::onTestPrint(
    const printedge::services::printer::PrinterItem &item) {
  QString err;
  if (!printerService_->sendTestPrint(item.id, err)) {
    showBanner(err, true);
    return;
  }
  showBanner(QStringLiteral("Test print terkirim ke %1").arg(item.product));
}

} // namespace printedge::ui
