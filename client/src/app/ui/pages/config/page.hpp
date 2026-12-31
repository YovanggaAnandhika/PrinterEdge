#pragma once

#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVector>
#include <QWidget>

#include "app/services/admin/services.hpp"
#include "app/services/auth/services.hpp"
#include "app/services/logs/services.hpp"
#include "app/services/printer/model.hpp"
#include "app/ui/pages/config/database.hpp"
#include "app/ui/pages/config/rules.hpp"

namespace printedge::ui::pages {

class ConfigPage : public QWidget {
    Q_OBJECT

public:
    ConfigPage(printedge::services::auth::AuthService* authService,
               printedge::services::logs::LogService* logService,
               printedge::services::admin::AdminService* adminService,
               QWidget* parent = nullptr);

    void refresh(const QVector<printedge::services::printer::PrinterItem>& printers);
    void updatePrinters(const QVector<printedge::services::printer::PrinterItem>& printers);
    bool isInRuleEdit() const { return viewStack_ && viewStack_->currentIndex() == 2; }
    void backToTabs();

signals:
    void viewPrinterRequested(const printedge::services::printer::PrinterItem& item);
    void breadcrumbChanged(const QString& text);

private slots:
    void onSave();
    void onSaveRule();

private:
    void setStatus(const QString& msg, bool isError = false);

    printedge::services::auth::AuthService* authService_ = nullptr;
    printedge::services::admin::AdminService* adminService_ = nullptr;
    QVector<printedge::services::printer::PrinterItem> printers_;

    QStackedWidget* viewStack_ = nullptr;
    QLabel* lockedTitle_ = nullptr;
    QLabel* lockedSub_ = nullptr;

    QLineEdit* serverNameEdit_ = nullptr;
    QSpinBox* idleSpin_ = nullptr;
    ConfigRulesTab* rulesTab_ = nullptr;
    ConfigDatabaseTab* dbTab_ = nullptr;
    RuleEditPage* ruleEditPage_ = nullptr;

    QWidget* bottomBar_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace printedge::ui::pages
