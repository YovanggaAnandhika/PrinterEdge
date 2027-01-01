#include "app/ui/pages/config/page.hpp"

#include <QAbstractSpinBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

namespace printedge::ui::pages {

namespace {
QFrame* makeSettingRow(const QString& label, const QString& hint, QWidget* control, QWidget* parent) {
    auto* rowFrame = new QFrame(parent);
    rowFrame->setObjectName(QStringLiteral("SettingRow"));
    rowFrame->setStyleSheet(QStringLiteral(
        "QFrame#SettingRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* row = new QHBoxLayout(rowFrame);
    row->setContentsMargins(28, 18, 28, 18);
    row->setSpacing(16);
    auto* left = new QVBoxLayout();
    left->setSpacing(2);
    auto* lbl = new QLabel(label, rowFrame);
    lbl->setObjectName(QStringLiteral("CardTitle"));
    auto* sub = new QLabel(hint, rowFrame);
    sub->setObjectName(QStringLiteral("CardMeta"));
    left->addWidget(lbl);
    left->addWidget(sub);
    row->addLayout(left, 1);
    row->addWidget(control);
    return rowFrame;
}
} // namespace

ConfigPage::ConfigPage(printedge::services::auth::AuthService* authService,
                       printedge::services::logs::LogService* logService,
                       printedge::services::admin::AdminService* adminService,
                       QWidget* parent)
    : QWidget(parent), authService_(authService), adminService_(adminService) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* topWrap = new QWidget(this);
    topWrap->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* topLay = new QVBoxLayout(topWrap);
    topLay->setContentsMargins(0, 0, 0, 0);
    topLay->setSpacing(0);

    auto* pageHead = new QFrame(topWrap);
    pageHead->setObjectName(QStringLiteral("PageHead"));
    pageHead->setStyleSheet(QStringLiteral(
        "QFrame#PageHead { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* hCol = new QVBoxLayout(pageHead);
    hCol->setContentsMargins(28, 16, 28, 14);
    hCol->setSpacing(2);
    auto* hTitle = new QLabel(QStringLiteral("Konfigurasi"), pageHead);
    hTitle->setObjectName(QStringLiteral("PageTitle"));
    auto* hSub = new QLabel(QStringLiteral("Server & Database"), pageHead);
    hSub->setObjectName(QStringLiteral("PageSub"));
    hCol->addWidget(hTitle);
    hCol->addWidget(hSub);
    topLay->addWidget(pageHead);

    viewStack_ = new QStackedWidget(topWrap);

    auto* lockedPage = new QWidget(viewStack_);
    auto* lockedLay = new QVBoxLayout(lockedPage);
    lockedLay->setContentsMargins(0, 0, 0, 0);
    lockedLay->setSpacing(0);
    auto* lockedRow = new QFrame(lockedPage);
    lockedRow->setObjectName(QStringLiteral("LockedRow"));
    lockedRow->setStyleSheet(QStringLiteral(
        "QFrame#LockedRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* lcLay = new QVBoxLayout(lockedRow);
    lcLay->setContentsMargins(28, 22, 28, 22);
    lcLay->setSpacing(4);
    lockedTitle_ = new QLabel(QStringLiteral("Akses Admin Diperlukan"), lockedRow);
    lockedTitle_->setObjectName(QStringLiteral("CardTitle"));
    lockedSub_ = new QLabel(QStringLiteral("Hubungkan dengan password Admin di halaman Pindai."), lockedRow);
    lockedSub_->setObjectName(QStringLiteral("CardMeta"));
    lcLay->addWidget(lockedTitle_);
    lcLay->addWidget(lockedSub_);
    lockedLay->addWidget(lockedRow);
    lockedLay->addStretch();
    viewStack_->addWidget(lockedPage);

    auto* tabs = new QTabWidget(viewStack_);
    tabs->tabBar()->setElideMode(Qt::ElideNone);
    tabs->tabBar()->setExpanding(false);
    tabs->tabBar()->setUsesScrollButtons(true);

    auto* tabGeneral = new QWidget(tabs);
    auto* genScroll = new QScrollArea(tabGeneral);
    genScroll->setFrameShape(QFrame::NoFrame);
    genScroll->setWidgetResizable(true);
    auto* genContent = new QWidget(genScroll);
    genContent->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* genBody = new QVBoxLayout(genContent);
    genBody->setContentsMargins(0, 0, 0, 0);
    genBody->setSpacing(0);

    serverNameEdit_ = new QLineEdit(genContent);
    serverNameEdit_->setFixedWidth(220);
    idleSpin_ = new QSpinBox(genContent);
    idleSpin_->setButtonSymbols(QAbstractSpinBox::NoButtons);
    idleSpin_->setRange(10, 3600);
    idleSpin_->setSuffix(QStringLiteral(" detik"));
    idleSpin_->setFixedWidth(120);

    genBody->addWidget(makeSettingRow(
        QStringLiteral("Nama Server"), QStringLiteral("Identitas mDNS di jaringan"), serverNameEdit_, genContent));
    genBody->addWidget(makeSettingRow(
        QStringLiteral("Batas Idle USB"), QStringLiteral("Auto-release lock Virtual USB"), idleSpin_, genContent));
    genBody->addStretch();
    genScroll->setWidget(genContent);

    auto* tabGenLay = new QVBoxLayout(tabGeneral);
    tabGenLay->setContentsMargins(0, 0, 0, 0);
    tabGenLay->addWidget(genScroll);
    tabs->addTab(tabGeneral, QStringLiteral("Umum"));

    rulesTab_ = new ConfigRulesTab(adminService_, tabs);
    connect(rulesTab_, &ConfigRulesTab::viewPrinterRequested, this, &ConfigPage::viewPrinterRequested);
    connect(rulesTab_, &ConfigRulesTab::statusMessage, this, &ConfigPage::setStatus);
    connect(rulesTab_, &ConfigRulesTab::editRuleRequested, this, [this](const printedge::services::printer::PrinterItem& item) {
        ruleEditPage_->open(item);
        bottomBar_->setVisible(false);
        viewStack_->setCurrentIndex(2);
        emit breadcrumbChanged(QStringLiteral("Pengaturan  /  Konfigurasi  /  Edit Aturan"));
    });
    tabs->addTab(rulesTab_, QStringLiteral("Printer && Lock"));

    dbTab_ = new ConfigDatabaseTab(logService, adminService_, tabs);
    connect(dbTab_, &ConfigDatabaseTab::statusMessage, this, &ConfigPage::setStatus);
    tabs->addTab(dbTab_, QStringLiteral("Database && Log"));

    viewStack_->addWidget(tabs);

    ruleEditPage_ = new RuleEditPage(viewStack_);
    connect(ruleEditPage_, &RuleEditPage::backRequested, this, &ConfigPage::backToTabs);
    connect(ruleEditPage_, &RuleEditPage::saveRequested, this, &ConfigPage::onSaveRule);
    viewStack_->addWidget(ruleEditPage_);

    topLay->addWidget(viewStack_, 1);
    root->addWidget(topWrap, 1);

    auto* bar = new QFrame(this);
    bar->setObjectName(QStringLiteral("BottomSaveBar"));
    bar->setStyleSheet(QStringLiteral("QFrame#BottomSaveBar { background-color: #FFFFFF; border: none; }"));
    bottomBar_ = bar;
    auto* barLay = new QVBoxLayout(bar);
    barLay->setContentsMargins(0, 0, 0, 0);
    barLay->setSpacing(0);

    statusLabel_ = new QLabel(bar);
    statusLabel_->setContentsMargins(28, 10, 28, 10);
    statusLabel_->setVisible(false);

    auto* saveBtn = new QPushButton(QStringLiteral("Simpan Konfigurasi"), bar);
    saveBtn->setMinimumHeight(48);
    saveBtn->setCursor(Qt::PointingHandCursor);
    saveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFE500; color: #0F172A; border: none; border-top: 2px solid #0F172A; border-radius: 0px; font-size: 14px; font-weight: 900; }"
        "QPushButton:hover { background-color: #FACC15; }"
        "QPushButton:pressed { background-color: #EAB308; }"));
    connect(saveBtn, &QPushButton::clicked, this, &ConfigPage::onSave);

    barLay->addWidget(statusLabel_);
    barLay->addWidget(saveBtn);
    root->addWidget(bar);
    bottomBar_->setVisible(false);
}

void ConfigPage::refresh(const QVector<printedge::services::printer::PrinterItem>& printers) {
    printers_ = printers;
    if (!authService_->isLoggedIn()) {
        lockedTitle_->setText(QStringLiteral("Server Offline"));
        lockedSub_->setText(QStringLiteral("Hubungkan ke server pada halaman Pindai."));
        viewStack_->setCurrentIndex(0);
        bottomBar_->setVisible(false);
        return;
    }
    if (!authService_->isAdmin()) {
        lockedTitle_->setText(QStringLiteral("Akses Admin Diperlukan"));
        lockedSub_->setText(QStringLiteral("Login dengan password Admin pada halaman Pindai."));
        viewStack_->setCurrentIndex(0);
        bottomBar_->setVisible(false);
        return;
    }

    viewStack_->setCurrentIndex(1);
    bottomBar_->setVisible(true);

    printedge::services::admin::ServerConfigData cfg;
    QString err;
    if (adminService_->getConfig(cfg, err)) {
        serverNameEdit_->setText(cfg.serverName);
        idleSpin_->setValue(static_cast<int>(cfg.idleReleaseSeconds));
        statusLabel_->setVisible(false);
    } else {
        setStatus(err, true);
    }
    rulesTab_->setPrinters(printers_);
    dbTab_->refresh();
}

void ConfigPage::updatePrinters(const QVector<printedge::services::printer::PrinterItem>& printers) {
    printers_ = printers;
    if (rulesTab_) {
        rulesTab_->setPrinters(printers_);
    }
}

void ConfigPage::backToTabs() {
    if (!authService_->isLoggedIn() || !authService_->isAdmin()) return;
    viewStack_->setCurrentIndex(1);
    bottomBar_->setVisible(true);
    emit breadcrumbChanged(QStringLiteral("Pengaturan  /  Konfigurasi"));
}

void ConfigPage::onSave() {
    printedge::services::admin::ServerConfigData cfg;
    cfg.serverName = serverNameEdit_->text().trimmed();
    cfg.idleReleaseSeconds = static_cast<quint64>(idleSpin_->value());
    for (const auto& p : printers_) {
        cfg.rules.append({p.id, p.alias, p.isVirtualUsb});
    }

    QString err;
    if (!adminService_->updateConfig(cfg, err)) {
        setStatus(err, true);
        return;
    }
    setStatus(QStringLiteral("Konfigurasi tersimpan."));
}

void ConfigPage::onSaveRule() {
    printedge::services::admin::ServerConfigData cfg;
    cfg.serverName = serverNameEdit_->text().trimmed();
    cfg.idleReleaseSeconds = static_cast<quint64>(idleSpin_->value());

    const QString targetId = ruleEditPage_->printerId();
    const QString newAlias = ruleEditPage_->aliasText();
    const bool newUsb = ruleEditPage_->isVirtualUsb();

    for (const auto& p : printers_) {
        if (p.id == targetId) {
            cfg.rules.append({p.id, newAlias, newUsb});
        } else {
            cfg.rules.append({p.id, p.alias, p.isVirtualUsb});
        }
    }

    QString err;
    if (!adminService_->updateConfig(cfg, err)) {
        ruleEditPage_->showError(err);
        return;
    }

    for (auto& p : printers_) {
        if (p.id == targetId) {
            p.alias = newAlias;
            p.isVirtualUsb = newUsb;
        }
    }
    rulesTab_->setPrinters(printers_);
    backToTabs();
    setStatus(QStringLiteral("Aturan printer tersimpan."));
}

void ConfigPage::setStatus(const QString& msg, bool isError) {
    statusLabel_->setStyleSheet(isError
        ? QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;")
        : QStringLiteral("color: #047857; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
    statusLabel_->setText(msg);
    statusLabel_->setVisible(!msg.isEmpty());
}

} // namespace printedge::ui::pages
