#include "app/ui/pages/config/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QAbstractSpinBox>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QTabBar>
#include <QTabWidget>

namespace printedge::ui::pages {

namespace {
QFrame* makeSettingRow(const QString& label, const QString& hint, QWidget* control, QWidget* parent) {
    auto* rowFrame = new QFrame(parent);
    rowFrame->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
        "QFrame QLabel { background: transparent; border: none; }"));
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
    : QWidget(parent),
      authService_(authService),
      logService_(logService),
      adminService_(adminService) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* topWrap = new QWidget(this);
    topWrap->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* topLay = new QVBoxLayout(topWrap);
    topLay->setContentsMargins(0, 0, 0, 0);
    topLay->setSpacing(0);

    auto* pageHead = new QFrame(topWrap);
    pageHead->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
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

    // View 0: Locked / Offline State (edge-to-edge)
    auto* lockedPage = new QWidget(viewStack_);
    auto* lockedLay = new QVBoxLayout(lockedPage);
    lockedLay->setContentsMargins(0, 0, 0, 0);
    lockedLay->setSpacing(0);
    auto* lockedRow = new QFrame(lockedPage);
    lockedRow->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
        "QFrame QLabel { background: transparent; border: none; }"));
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

    // View 1: Admin Tabbed Settings (edge-to-edge, non-eliding)
    auto* tabs = new QTabWidget(viewStack_);
    tabs->tabBar()->setElideMode(Qt::ElideNone);
    tabs->tabBar()->setExpanding(false);
    tabs->tabBar()->setUsesScrollButtons(true);

    // Tab 1: Umum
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

    // Tab 2: Printer & Lock
    auto* tabPrinters = new QWidget(tabs);
    auto* prScroll = new QScrollArea(tabPrinters);
    prScroll->setFrameShape(QFrame::NoFrame);
    prScroll->setWidgetResizable(true);
    auto* prContent = new QWidget(prScroll);
    prContent->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    rulesLayout_ = new QVBoxLayout(prContent);
    rulesLayout_->setContentsMargins(0, 0, 0, 0);
    rulesLayout_->setSpacing(0);
    prScroll->setWidget(prContent);
    auto* tabPrLay = new QVBoxLayout(tabPrinters);
    tabPrLay->setContentsMargins(0, 0, 0, 0);
    tabPrLay->addWidget(prScroll);
    tabs->addTab(tabPrinters, QStringLiteral("Printer & Lock"));

    // Tab 3: Database & Log
    auto* tabDb = new QWidget(tabs);
    auto* dbLay = new QVBoxLayout(tabDb);
    dbLay->setContentsMargins(0, 0, 0, 0);
    dbLay->setSpacing(0);

    auto* dbBar = new QFrame(tabDb);
    dbBar->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #F8FAFC; border: none; border-bottom: 1px solid #E2E8F0; }"
        "QFrame QLabel { background: transparent; border: none; }"));
    auto* dbRow = new QHBoxLayout(dbBar);
    dbRow->setContentsMargins(28, 12, 28, 12);
    dbRow->setSpacing(16);

    dbDriverPill_ = new QLabel(QStringLiteral("Driver: sqlite"), dbBar);
    dbDriverPill_->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 600; color: #1D4ED8;"));
    dbMigPill_ = new QLabel(QStringLiteral("Migrasi: 0"), dbBar);
    dbMigPill_->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 600; color: #059669;"));
    dbLogPill_ = new QLabel(QStringLiteral("Log: 0"), dbBar);
    dbLogPill_->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 600; color: #64748B;"));

    auto* seedBtn = new QPushButton(dbBar);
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
    dbLay->addWidget(dbBar);

    auto* logsScroll = new QScrollArea(tabDb);
    logsScroll->setFrameShape(QFrame::NoFrame);
    logsScroll->setWidgetResizable(true);
    auto* logsContent = new QWidget(logsScroll);
    logsContent->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    logsLayout_ = new QVBoxLayout(logsContent);
    logsLayout_->setContentsMargins(0, 0, 0, 0);
    logsLayout_->setSpacing(0);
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
        auto* emptyRow = new QFrame(this);
        emptyRow->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border-bottom: 1px solid #E2E8F0;"));
        auto* lay = new QHBoxLayout(emptyRow);
        lay->setContentsMargins(28, 20, 28, 20);
        auto* empty = new QLabel(QStringLiteral("Tidak ada printer USB."), emptyRow);
        empty->setObjectName(QStringLiteral("CardMeta"));
        lay->addWidget(empty);
        rulesLayout_->addWidget(emptyRow);
        rulesLayout_->addStretch();
        return;
    }

    for (const auto& p : printers_) {
        auto* rowFrame = new QFrame(this);
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
            "QFrame QLabel { background: transparent; border: none; }"));
        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 14, 28, 14);
        row->setSpacing(12);

        auto* aliasEdit = new QLineEdit(p.alias.isEmpty() ? p.product : p.alias, rowFrame);
        auto* modeCombo = new QComboBox(rowFrame);
        modeCombo->addItems({QStringLiteral("Virtual USB"), QStringLiteral("Network")});
        modeCombo->setCurrentIndex(p.isVirtualUsb ? 0 : 1);

        auto* lockLbl = new QLabel(
            p.locked ? QStringLiteral("● Terkunci: %1").arg(p.lockedBy) : QStringLiteral("● Bebas"), rowFrame);
        lockLbl->setStyleSheet(p.locked
            ? QStringLiteral("color: #B45309; font-size: 12px; font-weight: 600;")
            : QStringLiteral("color: #059669; font-size: 12px; font-weight: 600;"));

        auto* kickBtn = new QPushButton(rowFrame);
        kickBtn->setObjectName(QStringLiteral("IconDangerBtn"));
        kickBtn->setIcon(theme::makeIcon(theme::IconKind::Detach, QColor(QStringLiteral("#DC2626"))));
        kickBtn->setIconSize(QSize(15, 15));
        kickBtn->setToolTip(QStringLiteral("Paksa Lepas Lock USB (Kick)"));
        kickBtn->setEnabled(p.locked);
        connect(kickBtn, &QPushButton::clicked, this, [this, id = p.id, lockLbl, kickBtn]() {
            QString err;
            if (!adminService_->kickLock(id, err)) {
                setStatus(err, true);
                return;
            }
            lockLbl->setText(QStringLiteral("● Bebas"));
            lockLbl->setStyleSheet(QStringLiteral("color: #059669; font-size: 12px; font-weight: 600;"));
            kickBtn->setEnabled(false);
            setStatus(QStringLiteral("Lock dilepas."));
        });

        row->addWidget(aliasEdit, 2);
        row->addWidget(modeCombo, 1);
        row->addWidget(lockLbl);
        row->addWidget(kickBtn);
        rulesLayout_->addWidget(rowFrame);

        ruleWidgets_.append(RuleWidgets{p.id, aliasEdit, modeCombo});
    }
    rulesLayout_->addStretch();
}

void ConfigPage::refreshDbAndLogs() {
    printedge::services::admin::DbStatusData db;
    QString err;
    if (adminService_->getDbStatus(db, err)) {
        dbDriverPill_->setText(QStringLiteral("Driver: %1").arg(db.driver));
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
            auto* rowFrame = new QFrame(this);
            rowFrame->setStyleSheet(QStringLiteral(
                "QFrame { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
                "QFrame QLabel { background: transparent; border: none; }"));
            auto* row = new QHBoxLayout(rowFrame);
            row->setContentsMargins(28, 12, 28, 12);
            auto* info = new QLabel(
                QStringLiteral("%1 · %2 (%3 B)").arg(l.printerId, l.clientName).arg(l.bytesCount), rowFrame);
            info->setObjectName(QStringLiteral("CardMeta"));
            const bool ok = (l.status == QStringLiteral("ok"));
            auto* st = new QLabel(ok ? QStringLiteral("● ok") : QStringLiteral("● %1").arg(l.status), rowFrame);
            st->setStyleSheet(ok
                ? QStringLiteral("color: #059669; font-size: 12px; font-weight: 600;")
                : QStringLiteral("color: #B45309; font-size: 12px; font-weight: 600;"));
            row->addWidget(info, 1);
            row->addWidget(st);
            logsLayout_->addWidget(rowFrame);
        }
    } else {
        auto* emptyRow = new QFrame(this);
        emptyRow->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border-bottom: 1px solid #E2E8F0;"));
        auto* lay = new QHBoxLayout(emptyRow);
        lay->setContentsMargins(28, 18, 28, 18);
        auto* empty = new QLabel(QStringLiteral("Belum ada log cetak."), emptyRow);
        empty->setObjectName(QStringLiteral("CardMeta"));
        lay->addWidget(empty);
        logsLayout_->addWidget(emptyRow);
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
