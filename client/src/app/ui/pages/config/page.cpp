#include "app/ui/pages/config/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QAbstractSpinBox>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>

namespace printedge::ui::pages {

namespace {
QHBoxLayout* makeSettingRow(const QString& label, const QString& hint, QWidget* control, QWidget* parent) {
    auto* row = new QHBoxLayout();
    row->setSpacing(16);
    auto* left = new QVBoxLayout();
    left->setSpacing(2);
    auto* lbl = new QLabel(label, parent);
    lbl->setObjectName(QStringLiteral("CardTitle"));
    auto* sub = new QLabel(hint, parent);
    sub->setObjectName(QStringLiteral("CardMeta"));
    left->addWidget(lbl);
    left->addWidget(sub);
    row->addLayout(left, 1);
    row->addWidget(control);
    return row;
}
} // namespace

ConfigPage::ConfigPage(printedge::services::auth::AuthService* authService,
                       printedge::services::logs::LogService* logService,
                       printedge::services::admin::AdminService* adminService,
                       QWidget* parent)
    : QWidget(parent),
      authService_(authService),
      logService_(logService),
      adminService_(adminService) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* topBar = new QFrame(this);
    topBar->setObjectName(QStringLiteral("TopBar"));
    auto* topBarLay = new QHBoxLayout(topBar);
    topBarLay->setContentsMargins(28, 16, 28, 16);
    auto* title = new QLabel(QStringLiteral("Konfigurasi"), topBar);
    title->setObjectName(QStringLiteral("PageTitle"));
    topBarLay->addWidget(title);
    topBarLay->addStretch();
    root->addWidget(topBar);

    auto* topWrap = new QWidget(this);
    auto* topLay = new QVBoxLayout(topWrap);
    topLay->setContentsMargins(28, 16, 28, 12);
    topLay->setSpacing(14);

    viewStack_ = new QStackedWidget(topWrap);

    // View 0: Locked / Offline State
    auto* lockedPage = new QWidget(viewStack_);
    auto* lockedLay = new QVBoxLayout(lockedPage);
    lockedLay->setContentsMargins(0, 24, 0, 0);
    auto* lockedCard = new QFrame(lockedPage);
    lockedCard->setObjectName(QStringLiteral("Card"));
    auto* lcLay = new QVBoxLayout(lockedCard);
    lcLay->setContentsMargins(24, 28, 24, 28);
    lcLay->setSpacing(6);
    lockedTitle_ = new QLabel(QStringLiteral("Akses Admin Diperlukan"), lockedCard);
    lockedTitle_->setObjectName(QStringLiteral("CardTitle"));
    lockedSub_ = new QLabel(QStringLiteral("Hubungkan dengan password Admin di halaman Pindai."), lockedCard);
    lockedSub_->setObjectName(QStringLiteral("CardMeta"));
    lcLay->addWidget(lockedTitle_);
    lcLay->addWidget(lockedSub_);
    lockedLay->addWidget(lockedCard);
    lockedLay->addStretch();
    viewStack_->addWidget(lockedPage);

    // View 1: Admin Tabbed Settings
    auto* tabs = new QTabWidget(viewStack_);

    // Tab 1: Umum & Password
    auto* tabGeneral = new QWidget(tabs);
    auto* genScroll = new QScrollArea(tabGeneral);
    genScroll->setWidgetResizable(true);
    auto* genContent = new QWidget(genScroll);
    genContent->setObjectName(QStringLiteral("ScrollContent"));
    auto* genBody = new QVBoxLayout(genContent);
    genBody->setContentsMargins(0, 12, 0, 12);
    genBody->setSpacing(14);

    auto* srvCard = new QFrame(genContent);
    srvCard->setObjectName(QStringLiteral("Card"));
    auto* srvLay = new QVBoxLayout(srvCard);
    srvLay->setContentsMargins(20, 18, 20, 18);
    srvLay->setSpacing(16);

    serverNameEdit_ = new QLineEdit(srvCard);
    serverNameEdit_->setFixedWidth(220);
    idleSpin_ = new QSpinBox(srvCard);
    idleSpin_->setButtonSymbols(QAbstractSpinBox::NoButtons);
    idleSpin_->setRange(10, 3600);
    idleSpin_->setSuffix(QStringLiteral(" detik"));
    idleSpin_->setFixedWidth(120);

    srvLay->addLayout(makeSettingRow(
        QStringLiteral("Nama Server"), QStringLiteral("Identitas mDNS di jaringan"), serverNameEdit_, srvCard));
    srvLay->addLayout(makeSettingRow(
        QStringLiteral("Batas Idle USB"), QStringLiteral("Auto-release lock Virtual USB"), idleSpin_, srvCard));
    genBody->addWidget(srvCard);

    auto* pwCard = new QFrame(genContent);
    pwCard->setObjectName(QStringLiteral("Card"));
    auto* pwLay = new QVBoxLayout(pwCard);
    pwLay->setContentsMargins(20, 18, 20, 18);
    pwLay->setSpacing(12);

    auto* pwTitle = new QLabel(QStringLiteral("Password"), pwCard);
    pwTitle->setObjectName(QStringLiteral("CardTitle"));
    pwLay->addWidget(pwTitle);

    auto* pwRow = new QHBoxLayout();
    pwRow->setSpacing(10);
    roleCombo_ = new QComboBox(pwCard);
    roleCombo_->addItems({QStringLiteral("User"), QStringLiteral("Admin")});
    roleCombo_->setMinimumWidth(95);
    curPwEdit_ = new QLineEdit(pwCard);
    curPwEdit_->setEchoMode(QLineEdit::Password);
    curPwEdit_->setPlaceholderText(QStringLiteral("Password lama"));
    newPwEdit_ = new QLineEdit(pwCard);
    newPwEdit_->setEchoMode(QLineEdit::Password);
    newPwEdit_->setPlaceholderText(QStringLiteral("Password baru"));

    auto* pwBtn = new QPushButton(pwCard);
    pwBtn->setObjectName(QStringLiteral("IconBtn"));
    pwBtn->setIcon(theme::makeIcon(theme::IconKind::Key));
    pwBtn->setIconSize(QSize(16, 16));
    pwBtn->setToolTip(QStringLiteral("Simpan Password"));
    connect(pwBtn, &QPushButton::clicked, this, &ConfigPage::onChangePassword);

    pwRow->addWidget(roleCombo_);
    pwRow->addWidget(curPwEdit_, 1);
    pwRow->addWidget(newPwEdit_, 1);
    pwRow->addWidget(pwBtn);
    pwLay->addLayout(pwRow);
    genBody->addWidget(pwCard);
    genBody->addStretch();
    genScroll->setWidget(genContent);

    auto* tabGenLay = new QVBoxLayout(tabGeneral);
    tabGenLay->setContentsMargins(0, 0, 0, 0);
    tabGenLay->addWidget(genScroll);
    tabs->addTab(tabGeneral, QStringLiteral("Umum"));

    // Tab 2: Printer & Lock
    auto* tabPrinters = new QWidget(tabs);
    auto* prScroll = new QScrollArea(tabPrinters);
    prScroll->setWidgetResizable(true);
    auto* prContent = new QWidget(prScroll);
    prContent->setObjectName(QStringLiteral("ScrollContent"));
    rulesLayout_ = new QVBoxLayout(prContent);
    rulesLayout_->setContentsMargins(0, 12, 0, 12);
    rulesLayout_->setSpacing(10);
    prScroll->setWidget(prContent);
    auto* tabPrLay = new QVBoxLayout(tabPrinters);
    tabPrLay->setContentsMargins(0, 0, 0, 0);
    tabPrLay->addWidget(prScroll);
    tabs->addTab(tabPrinters, QStringLiteral("Printer & Lock"));

    // Tab 3: Database & Log
    auto* tabDb = new QWidget(tabs);
    auto* dbLay = new QVBoxLayout(tabDb);
    dbLay->setContentsMargins(0, 12, 0, 12);
    dbLay->setSpacing(12);

    auto* dbCard = new QFrame(tabDb);
    dbCard->setObjectName(QStringLiteral("Card"));
    auto* dbRow = new QHBoxLayout(dbCard);
    dbRow->setContentsMargins(16, 12, 16, 12);
    dbRow->setSpacing(10);

    dbDriverPill_ = new QLabel(QStringLiteral("sqlite"), dbCard);
    dbDriverPill_->setObjectName(QStringLiteral("PillBlue"));
    dbMigPill_ = new QLabel(QStringLiteral("Migrasi: 0"), dbCard);
    dbMigPill_->setObjectName(QStringLiteral("PillGreen"));
    dbLogPill_ = new QLabel(QStringLiteral("Log: 0"), dbCard);
    dbLogPill_->setObjectName(QStringLiteral("PillMuted"));

    auto* seedBtn = new QPushButton(dbCard);
    seedBtn->setObjectName(QStringLiteral("IconBtn"));
    seedBtn->setIcon(theme::makeIcon(theme::IconKind::Refresh));
    seedBtn->setIconSize(QSize(16, 16));
    seedBtn->setToolTip(QStringLiteral("Jalankan Seeder"));
    connect(seedBtn, &QPushButton::clicked, this, &ConfigPage::onRunSeed);

    dbRow->addWidget(dbDriverPill_);
    dbRow->addWidget(dbMigPill_);
    dbRow->addWidget(dbLogPill_);
    dbRow->addStretch();
    dbRow->addWidget(seedBtn);
    dbLay->addWidget(dbCard);

    auto* logsScroll = new QScrollArea(tabDb);
    logsScroll->setWidgetResizable(true);
    auto* logsContent = new QWidget(logsScroll);
    logsContent->setObjectName(QStringLiteral("ScrollContent"));
    logsLayout_ = new QVBoxLayout(logsContent);
    logsLayout_->setContentsMargins(0, 0, 0, 0);
    logsLayout_->setSpacing(8);
    logsScroll->setWidget(logsContent);
    dbLay->addWidget(logsScroll, 1);

    tabs->addTab(tabDb, QStringLiteral("Database & Log"));

    viewStack_->addWidget(tabs);
    topLay->addWidget(viewStack_, 1);
    root->addWidget(topWrap, 1);

    // Edge-to-Edge Bottom Bar
    auto* bar = new QFrame(this);
    bar->setObjectName(QStringLiteral("BottomBar"));
    bottomBar_ = bar;
    auto* barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(28, 12, 28, 12);
    barLay->setSpacing(12);

    statusLabel_ = new QLabel(bar);
    auto* saveBtn = new QPushButton(bar);
    saveBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
    saveBtn->setIcon(theme::makeIcon(theme::IconKind::Save, QColor(QStringLiteral("#FFFFFF"))));
    saveBtn->setIconSize(QSize(16, 16));
    saveBtn->setToolTip(QStringLiteral("Simpan Konfigurasi"));
    connect(saveBtn, &QPushButton::clicked, this, &ConfigPage::onSave);

    barLay->addWidget(statusLabel_, 1);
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
        statusLabel_->clear();
    } else {
        setStatus(err, true);
    }
    rebuildRuleCards();
    refreshDbAndLogs();
}

void ConfigPage::rebuildRuleCards() {
    ruleWidgets_.clear();
    while (rulesLayout_->count() > 0) {
        QLayoutItem* item = rulesLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (printers_.isEmpty()) {
        auto* empty = new QLabel(QStringLiteral("Tidak ada printer USB."), this);
        empty->setObjectName(QStringLiteral("CardMeta"));
        rulesLayout_->addWidget(empty);
        rulesLayout_->addStretch();
        return;
    }

    for (const auto& p : printers_) {
        auto* card = new QFrame(this);
        card->setObjectName(QStringLiteral("Card"));
        auto* row = new QHBoxLayout(card);
        row->setContentsMargins(14, 10, 14, 10);
        row->setSpacing(10);

        auto* aliasEdit = new QLineEdit(p.alias.isEmpty() ? p.product : p.alias, card);
        auto* modeCombo = new QComboBox(card);
        modeCombo->addItems({QStringLiteral("Virtual USB"), QStringLiteral("Network")});
        modeCombo->setCurrentIndex(p.isVirtualUsb ? 0 : 1);

        auto* lockLbl = new QLabel(p.locked ? p.lockedBy : QStringLiteral("Free"), card);
        lockLbl->setObjectName(p.locked ? QStringLiteral("PillAmber") : QStringLiteral("PillGreen"));

        auto* kickBtn = new QPushButton(card);
        kickBtn->setObjectName(QStringLiteral("IconDangerBtn"));
        kickBtn->setIcon(theme::makeIcon(theme::IconKind::Detach, QColor(QStringLiteral("#DC2626"))));
        kickBtn->setIconSize(QSize(15, 15));
        kickBtn->setToolTip(QStringLiteral("Kick Lock"));
        kickBtn->setEnabled(p.locked);
        connect(kickBtn, &QPushButton::clicked, this, [this, id = p.id, lockLbl, kickBtn]() {
            QString err;
            if (!adminService_->kickLock(id, err)) {
                setStatus(err, true);
                return;
            }
            lockLbl->setText(QStringLiteral("Free"));
            lockLbl->setObjectName(QStringLiteral("PillGreen"));
            kickBtn->setEnabled(false);
            setStatus(QStringLiteral("Lock dilepas."));
        });

        row->addWidget(aliasEdit, 2);
        row->addWidget(modeCombo, 1);
        row->addWidget(lockLbl);
        row->addWidget(kickBtn);
        rulesLayout_->addWidget(card);

        ruleWidgets_.append(RuleWidgets{p.id, aliasEdit, modeCombo});
    }
    rulesLayout_->addStretch();
}

void ConfigPage::refreshDbAndLogs() {
    printedge::services::admin::DbStatusData db;
    QString err;
    if (adminService_->getDbStatus(db, err)) {
        dbDriverPill_->setText(db.driver);
        dbMigPill_->setText(QStringLiteral("Migrasi: %1").arg(db.migrationsApplied));
        dbLogPill_->setText(QStringLiteral("Log: %1").arg(db.totalLogs));
    }

    while (logsLayout_->count() > 0) {
        QLayoutItem* item = logsLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    QVector<printedge::services::logs::PrintLogItem> logs;
    if (logService_->listLogs(20, logs, err) && !logs.isEmpty()) {
        for (const auto& l : logs) {
            auto* card = new QFrame(this);
            card->setObjectName(QStringLiteral("Card"));
            auto* row = new QHBoxLayout(card);
            row->setContentsMargins(14, 10, 14, 10);
            auto* info = new QLabel(
                QStringLiteral("%1 · %2 (%3 B)").arg(l.printerId, l.clientName).arg(l.bytesCount), card);
            info->setObjectName(QStringLiteral("CardMeta"));
            auto* st = new QLabel(l.status, card);
            st->setObjectName(l.status == QStringLiteral("ok") ? QStringLiteral("PillGreen") : QStringLiteral("PillAmber"));
            row->addWidget(info, 1);
            row->addWidget(st);
            logsLayout_->addWidget(card);
        }
    } else {
        auto* empty = new QLabel(QStringLiteral("Belum ada log cetak."), this);
        empty->setObjectName(QStringLiteral("CardMeta"));
        logsLayout_->addWidget(empty);
    }
    logsLayout_->addStretch();
}

void ConfigPage::onSave() {
    printedge::services::admin::ServerConfigData cfg;
    cfg.serverName = serverNameEdit_->text().trimmed();
    cfg.idleReleaseSeconds = static_cast<quint64>(idleSpin_->value());

    for (const auto& rw : ruleWidgets_) {
        printedge::services::admin::PrinterRuleItem rule;
        rule.printerId = rw.printerId;
        rule.alias = rw.aliasEdit->text().trimmed();
        rule.isVirtualUsb = (rw.modeCombo->currentIndex() == 0);
        cfg.rules.append(rule);
    }

    QString err;
    if (!adminService_->updateConfig(cfg, err)) {
        setStatus(err, true);
        return;
    }
    setStatus(QStringLiteral("Konfigurasi tersimpan."));
}

void ConfigPage::onChangePassword() {
    QString err;
    const bool isAdmin = (roleCombo_->currentIndex() == 1);
    if (!authService_->changePassword(curPwEdit_->text(), newPwEdit_->text(), isAdmin, err)) {
        setStatus(err, true);
        return;
    }
    curPwEdit_->clear();
    newPwEdit_->clear();
    setStatus(QStringLiteral("Password diperbarui."));
}

void ConfigPage::onRunSeed() {
    QString err;
    if (!adminService_->runSeed(false, err)) {
        setStatus(err, true);
        return;
    }
    refreshDbAndLogs();
    setStatus(QStringLiteral("Seeder berhasil dijalankan."));
}

void ConfigPage::setStatus(const QString& msg, bool isError) {
    statusLabel_->setStyleSheet(isError ? QStringLiteral("color: #DC2626; font-size: 12px;")
                                        : QStringLiteral("color: #047857; font-size: 12px;"));
    statusLabel_->setText(msg);
}

} // namespace printedge::ui::pages
