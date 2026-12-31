#include "app/ui/tray/window.hpp"
#include "app/ui/theme/icons.hpp"
#include "app/ui/theme/style.hpp"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QHostInfo>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QStyle>
#include <QVBoxLayout>
#include <algorithm>

namespace printedge::ui {

namespace {
QIcon makeNavIcon(int kind, const QColor &color) {
  QPixmap pm(32, 32);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QPen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p.setBrush(Qt::NoBrush);

  if (kind == 0) {
    // Radar / Scan
    p.drawEllipse(QPointF(16, 16), 3.0, 3.0);
    p.drawArc(7, 7, 18, 18, 30 * 16, 120 * 16);
    p.drawArc(7, 7, 18, 18, 210 * 16, 120 * 16);
    p.drawArc(3, 3, 26, 26, 40 * 16, 100 * 16);
    p.drawArc(3, 3, 26, 26, 220 * 16, 100 * 16);
  } else if (kind == 1) {
    // Printer
    p.drawRoundedRect(7, 11, 18, 11, 2, 2);
    p.drawRect(10, 5, 12, 6);
    p.drawRect(10, 18, 12, 9);
  } else {
    // Sliders / Config
    p.drawLine(6, 9, 26, 9);
    p.drawLine(6, 16, 26, 16);
    p.drawLine(6, 23, 26, 23);
    p.setBrush(color);
    p.drawEllipse(QPointF(12, 9), 2.5, 2.5);
    p.drawEllipse(QPointF(21, 16), 2.5, 2.5);
    p.drawEllipse(QPointF(14, 23), 2.5, 2.5);
  }
  return QIcon(pm);
}
} // namespace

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

  auto *shell = new QWidget(this);
  shell->setObjectName(QStringLiteral("RootShell"));
  auto *root = new QHBoxLayout(shell);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(0);

  // Sidebar
  auto *sidebar = new QFrame(shell);
  sidebar->setObjectName(QStringLiteral("Sidebar"));
  sidebar->setFixedWidth(220);
  auto *sideLay = new QVBoxLayout(sidebar);
  sideLay->setContentsMargins(16, 22, 16, 18);
  sideLay->setSpacing(8);

  auto *brand = new QLabel(QStringLiteral("PrintEdge"), sidebar);
  brand->setObjectName(QStringLiteral("BrandTitle"));
  auto *brandSub = new QLabel(QStringLiteral("Print Server"), sidebar);
  brandSub->setObjectName(QStringLiteral("BrandSub"));
  sideLay->addWidget(brand);
  sideLay->addWidget(brandSub);
  sideLay->addSpacing(14);

  auto *navGroup = new QButtonGroup(this);
  navGroup->setExclusive(true);

  auto makeNav = [&](const QString &text, theme::IconKind kind, int idx) {
    auto *btn = new QPushButton(text, sidebar);
    btn->setObjectName(QStringLiteral("NavBtn"));
    btn->setCheckable(true);
    btn->setIcon(theme::makeIcon(kind, QColor(QStringLiteral("#475569"))));
    btn->setIconSize(QSize(16, 16));
    navGroup->addButton(btn, idx);
    sideLay->addWidget(btn);
    return btn;
  };

  navScan_ = makeNav(QStringLiteral("  Pindai"), theme::IconKind::Scan, 0);
  navPrinters_ = makeNav(QStringLiteral("  Printer"), theme::IconKind::Printer, 1);
  navConfig_ = makeNav(QStringLiteral("  Konfigurasi"), theme::IconKind::Config, 2);
  navScan_->setChecked(true);

  sideLay->addStretch();

  auto *bottomRow = new QHBoxLayout();
  bottomRow->setSpacing(6);
  connBadge_ = new QLabel(QStringLiteral("Offline"), sidebar);
  connBadge_->setObjectName(QStringLiteral("PillMuted"));
  connBadge_->setAlignment(Qt::AlignCenter);

  disconnectBtn_ = new QPushButton(sidebar);
  disconnectBtn_->setObjectName(QStringLiteral("IconDangerBtn"));
  disconnectBtn_->setIcon(theme::makeIcon(theme::IconKind::Disconnect, QColor(QStringLiteral("#DC2626"))));
  disconnectBtn_->setIconSize(QSize(14, 14));
  disconnectBtn_->setToolTip(QStringLiteral("Disconnect"));
  disconnectBtn_->setVisible(false);
  connect(disconnectBtn_, &QPushButton::clicked, this,
          &TrayWindow::onDisconnectClicked);
  bottomRow->addWidget(connBadge_, 1);
  bottomRow->addWidget(disconnectBtn_);
  sideLay->addLayout(bottomRow);

  // Stacked Pages
  stack_ = new QStackedWidget(shell);
  scanPage_ = new pages::ScanPage(stack_);
  printersPage_ = new pages::PrintersPage(stack_);
  configPage_ =
      new pages::ConfigPage(authService_, logService_, adminService_, stack_);

  stack_->addWidget(scanPage_);
  stack_->addWidget(printersPage_);
  stack_->addWidget(configPage_);

  root->addWidget(sidebar);
  root->addWidget(stack_, 1);
  setCentralWidget(shell);

  // Tray icon
  trayIcon_->setIcon(style()->standardIcon(QStyle::SP_DriveNetIcon));
  auto *trayMenu = new QMenu(this);
  trayMenu->addAction(QStringLiteral("Buka PrintEdge"), this,
                      &QWidget::showNormal);
  trayMenu->addAction(QStringLiteral("Keluar"), qApp, &QCoreApplication::quit);
  trayIcon_->setContextMenu(trayMenu);
  trayIcon_->show();

  connect(navGroup, &QButtonGroup::idClicked, this, &TrayWindow::switchPage);
  connect(scanner_, &printedge::core::scan::Scanner::serverDiscovered,
          scanPage_, &pages::ScanPage::upsertServer);
  connect(scanPage_, &pages::ScanPage::scanRequested, scanner_,
          &printedge::core::scan::Scanner::scanNow);
  connect(scanPage_, &pages::ScanPage::connectRequested, this,
          &TrayWindow::onConnectRequested);

  connect(printerService_,
          &printedge::services::printer::PrinterService::printerConnected, this,
          &TrayWindow::onPrinterConnected, Qt::QueuedConnection);
  connect(printerService_,
          &printedge::services::printer::PrinterService::printerDisconnected,
          this, &TrayWindow::onPrinterDisconnected, Qt::QueuedConnection);
  connect(printerService_,
          &printedge::services::printer::PrinterService::printerUpdated, this,
          &TrayWindow::onPrinterUpdated, Qt::QueuedConnection);

  connect(printersPage_, &pages::PrintersPage::attachUsbRequested, this,
          &TrayWindow::onAttachUsb);
  connect(printersPage_, &pages::PrintersPage::detachUsbRequested, this,
          &TrayWindow::onDetachUsb);
  connect(printersPage_, &pages::PrintersPage::addNetworkRequested, this,
          &TrayWindow::onAddNetworkPrinter);
  connect(printersPage_, &pages::PrintersPage::testPrintRequested, this,
          &TrayWindow::onTestPrint);

  scanner_->start();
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

void TrayWindow::switchPage(int index) {
  stack_->setCurrentIndex(index);
  if (index == 2) {
    configPage_->refresh(printers_);
  }
}

void TrayWindow::onConnectRequested(const QString &host, quint16 port,
                                    const QString &password) {
  printerService_->stopWatch();
  printers_.clear();
  printersPage_->setPrinters(printers_);
  authService_->connectTo(host, port);

  QString err;
  if (!authService_->login(password, QHostInfo::localHostName(), err)) {
    scanPage_->setError(QStringLiteral("Login gagal: %1").arg(err));
    connBadge_->setText(QStringLiteral("Auth gagal"));
    connBadge_->setObjectName(QStringLiteral("PillAmber"));
    style()->unpolish(connBadge_);
    style()->polish(connBadge_);
    return;
  }

  const QString roleStr = authService_->isAdmin() ? QStringLiteral("Admin")
                                                  : QStringLiteral("User");
  disconnectBtn_->setVisible(true);
  connBadge_->setText(QStringLiteral("%1 (%2)").arg(host, roleStr));
  connBadge_->setObjectName(QStringLiteral("PillGreen"));
  style()->unpolish(connBadge_);
  style()->polish(connBadge_);
  printersPage_->setServerContext(
      QStringLiteral("%1:%2 · %3").arg(host).arg(port).arg(roleStr));

  printerService_->startWatch();
  navPrinters_->setChecked(true);
  switchPage(1);
}

void TrayWindow::onDisconnectClicked() {
  printerService_->stopWatch();
  printers_.clear();
  printersPage_->setPrinters(printers_);
  printersPage_->setServerContext(QStringLiteral("Offline"));
  disconnectBtn_->setVisible(false);
  connBadge_->setText(QStringLiteral("Offline"));
  connBadge_->setObjectName(QStringLiteral("PillMuted"));
  style()->unpolish(connBadge_);
  style()->polish(connBadge_);
  navScan_->setChecked(true);
  switchPage(0);
}

void TrayWindow::onPrinterConnected(
    const printedge::services::printer::PrinterItem &item) {
  for (auto &p : printers_) {
    if (p.id == item.id) {
      p = item;
      printersPage_->setPrinters(printers_);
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
    printersPage_->setFeedback(err, true);
    return;
  }
  printersPage_->setFeedback(
      QStringLiteral("Virtual USB terpasang: %1").arg(busId));
}

void TrayWindow::onDetachUsb(
    const printedge::services::printer::PrinterItem &item) {
  QString err;
  if (!usbService_->detachVirtualUsb(item.id, err)) {
    printersPage_->setFeedback(err, true);
    return;
  }
  printersPage_->setFeedback(
      QStringLiteral("Virtual USB dilepas: %1").arg(item.product));
}

void TrayWindow::onAddNetworkPrinter(
    const printedge::services::printer::PrinterItem &item) {
  QString err;
  if (!printerService_->registerNetworkPrinter(item, err)) {
    printersPage_->setFeedback(err, true);
    return;
  }
  const QString name = item.alias.isEmpty() ? item.product : item.alias;
  printersPage_->setFeedback(
      QStringLiteral("Printer jaringan terdaftar di OS: %1").arg(name));
}

void TrayWindow::onTestPrint(
    const printedge::services::printer::PrinterItem &item) {
  QString err;
  if (!printerService_->sendTestPrint(item.id, err)) {
    printersPage_->setFeedback(err, true);
    return;
  }
  printersPage_->setFeedback(
      QStringLiteral("Test print terkirim ke %1").arg(item.product));
}

} // namespace printedge::ui
