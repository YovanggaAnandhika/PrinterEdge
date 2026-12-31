#pragma once

#include <QButtonGroup>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSet>
#include <QStackedWidget>
#include <QSystemTrayIcon>
#include <QVector>

#include "app/infra/discovery/scanner.hpp"
#include "app/infra/transport/channel.hpp"
#include "app/services/admin/services.hpp"
#include "app/services/auth/services.hpp"
#include "app/services/logs/services.hpp"
#include "app/services/printer/services.hpp"
#include "app/services/usb/services.hpp"
#include "app/ui/pages/accounts/page.hpp"
#include "app/ui/pages/auth/page.hpp"
#include "app/ui/pages/config/page.hpp"
#include "app/ui/pages/printerdetail/page.hpp"
#include "app/ui/pages/printers/page.hpp"
#include "app/ui/pages/profile/page.hpp"

namespace printedge::ui {

class TrayWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit TrayWindow(QWidget* parent = nullptr);

public slots:
    void shutdown();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onCheckUsernameRequested(const QString& host, quint16 port, const QString& username);
    void onLoginRequested(const QString& host, quint16 port, const QString& serverName, const QString& username, const QString& pin);
    void onSeederRequested(const QString& host, quint16 port, const QString& adminPin, bool demo);
    void onDisconnectClicked();
    void onProfileAnchorClicked();
    void onPrinterConnected(const printedge::services::printer::PrinterItem& item);
    void onPrinterDisconnected(const QString& printerId);
    void onPrinterUpdated(const printedge::services::printer::PrinterItem& item);
    void onAttachUsb(const printedge::services::printer::PrinterItem& item);
    void onDetachUsb(const printedge::services::printer::PrinterItem& item);
    void onAddNetworkPrinter(const printedge::services::printer::PrinterItem& item);
    void onTestPrint(const printedge::services::printer::PrinterItem& item);

private:
    void switchPage(int index);
    void showBanner(const QString& message, bool isError = false);
    void openPrinterDetail(const printedge::services::printer::PrinterItem& item);
    void enterShell(const QString& serverName, const QString& username);
    void tryRestoreSession();

    printedge::core::grpcclient::GrpcChannel channel_;
    printedge::core::scan::Scanner* scanner_ = nullptr;
    printedge::services::auth::AuthService* authService_ = nullptr;
    printedge::services::printer::PrinterService* printerService_ = nullptr;
    printedge::services::logs::LogService* logService_ = nullptr;
    printedge::services::usb::UsbService* usbService_ = nullptr;
    printedge::services::admin::AdminService* adminService_ = nullptr;
    QSystemTrayIcon* trayIcon_ = nullptr;

    QStackedWidget* rootStack_ = nullptr;
    pages::AuthPage* authPage_ = nullptr;

    QLabel* brandTitle_ = nullptr;
    QLabel* brandSub_ = nullptr;
    QLabel* breadcrumbLabel_ = nullptr;
    QButtonGroup* navGroup_ = nullptr;
    QPushButton* navPrinters_ = nullptr;
    QPushButton* navConfig_ = nullptr;
    QPushButton* navAccounts_ = nullptr;
    QLabel* headerUserLabel_ = nullptr;
    QLabel* headerRoleLabel_ = nullptr;
    QPushButton* avatarBtn_ = nullptr;
    QLabel* feedbackBanner_ = nullptr;
    QStackedWidget* stack_ = nullptr;

    pages::PrintersPage* printersPage_ = nullptr;
    pages::PrinterDetailPage* printerDetailPage_ = nullptr;
    pages::ConfigPage* configPage_ = nullptr;
    pages::ProfilePage* profilePage_ = nullptr;
    pages::AccountsPage* accountsPage_ = nullptr;

    QVector<printedge::services::printer::PrinterItem> printers_;
    QSet<QString> installedPrinters_;
};

} // namespace printedge::ui
