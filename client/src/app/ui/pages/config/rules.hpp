#pragma once

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "app/services/admin/services.hpp"
#include "app/services/printer/model.hpp"

namespace printedge::ui::pages {

class ConfigRulesTab : public QWidget {
    Q_OBJECT

public:
    explicit ConfigRulesTab(printedge::services::admin::AdminService* adminService, QWidget* parent = nullptr);

    void setPrinters(const QVector<printedge::services::printer::PrinterItem>& printers);

signals:
    void viewPrinterRequested(const printedge::services::printer::PrinterItem& item);
    void editRuleRequested(const printedge::services::printer::PrinterItem& item);
    void statusMessage(const QString& msg, bool isError);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void kickPrinterLock(const QString& printerId);
    void rebuild();

    printedge::services::admin::AdminService* adminService_ = nullptr;
    QVector<printedge::services::printer::PrinterItem> printers_;
    QVBoxLayout* layout_ = nullptr;
};

class RuleEditPage : public QWidget {
    Q_OBJECT

public:
    explicit RuleEditPage(QWidget* parent = nullptr);

    void open(const printedge::services::printer::PrinterItem& item);
    void showError(const QString& msg);
    QString printerId() const { return printerId_; }
    QString aliasText() const { return aliasEdit_->text().trimmed(); }
    bool isVirtualUsb() const { return modeCombo_->currentIndex() == 0; }

signals:
    void backRequested();
    void saveRequested();

private:
    QString printerId_;
    QLineEdit* aliasEdit_ = nullptr;
    QComboBox* modeCombo_ = nullptr;
    QLabel* statusLbl_ = nullptr;
};

} // namespace printedge::ui::pages
