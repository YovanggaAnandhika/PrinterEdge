#pragma once

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "app/services/admin/services.hpp"
#include "app/services/auth/services.hpp"
#include "app/services/logs/services.hpp"
#include "app/services/printer/model.hpp"

namespace printedge::ui::pages {

class ConfigPage : public QWidget {
    Q_OBJECT

public:
    ConfigPage(printedge::services::auth::AuthService* authService,
               printedge::services::logs::LogService* logService,
               printedge::services::admin::AdminService* adminService,
               QWidget* parent = nullptr);

    void refresh(const QVector<printedge::services::printer::PrinterItem>& printers);
    bool isInRuleEdit() const { return viewStack_ && viewStack_->currentIndex() == 2; }
    void backToTabs();

signals:
    void viewPrinterRequested(const printedge::services::printer::PrinterItem& item);
    void breadcrumbChanged(const QString& text);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onSave();
    void onSaveRule();
    void onRunSeed();

private:
    void openRuleEdit(const printedge::services::printer::PrinterItem& item);
    void kickPrinterLock(const QString& printerId);
    void rebuildRuleCards();
    void refreshDbAndLogs();
    void setStatus(const QString& msg, bool isError = false);

    printedge::services::auth::AuthService* authService_ = nullptr;
    printedge::services::logs::LogService* logService_ = nullptr;
    printedge::services::admin::AdminService* adminService_ = nullptr;
    QVector<printedge::services::printer::PrinterItem> printers_;

    QStackedWidget* viewStack_ = nullptr;
    QLabel* lockedTitle_ = nullptr;
    QLabel* lockedSub_ = nullptr;

    QLineEdit* serverNameEdit_ = nullptr;
    QSpinBox* idleSpin_ = nullptr;
    QVBoxLayout* rulesLayout_ = nullptr;

    QString editRuleId_;
    QLineEdit* ruleAliasEdit_ = nullptr;
    QComboBox* ruleModeCombo_ = nullptr;
    QLabel* ruleEditStatus_ = nullptr;

    QLabel* dbDriverPill_ = nullptr;
    QLabel* dbMigPill_ = nullptr;
    QLabel* dbLogPill_ = nullptr;
    QVBoxLayout* logsLayout_ = nullptr;

    QWidget* bottomBar_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace printedge::ui::pages
