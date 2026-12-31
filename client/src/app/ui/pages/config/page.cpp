#include "app/ui/pages/config/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QAbstractSpinBox>
#include <QDateTime>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QTabBar>
#include <QTabWidget>

namespace printedge::ui::pages {

namespace {
QFrame* makeSettingRow(const QString& label, const QString& hint, QWidget* control, QWidget* parent) {
    auto* rowFrame = new QFrame(parent);
    rowFrame->setObjectName(QStringLiteral("SettingRow"));
    rowFrame->setStyleSheet(QStringLiteral(
        "QFrame#SettingRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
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
    pageHead->setObjectName(QStringLiteral("PageHead"));
    pageHead->setStyleSheet(QStringLiteral(
        "QFrame#PageHead { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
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
    lockedRow->setObjectName(QStringLiteral("LockedRow"));
    lockedRow->setStyleSheet(QStringLiteral(
        "QFrame#LockedRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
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
    tabs->addTab(tabPrinters, QStringLiteral("Printer && Lock"));

    // Tab 3: Database & Log
    auto* tabDb = new QWidget(tabs);
    auto* dbLay = new QVBoxLayout(tabDb);
    dbLay->setContentsMargins(0, 0, 0, 0);
    dbLay->setSpacing(0);

    auto* dbBar = new QFrame(tabDb);
    dbBar->setObjectName(QStringLiteral("DbBar"));
    dbBar->setStyleSheet(QStringLiteral(
        "QFrame#DbBar { background-color: #F8FAFC; border: none; border-bottom: 1px solid #E2E8F0; }"));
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

    tabs->addTab(tabDb, QStringLiteral("Database && Log"));

    viewStack_->addWidget(tabs);

    // View 2: Dedicated Edit Aturan Printer Page (edge-to-edge, full-width bottom Save)
    auto* ruleEditPage = new QWidget(viewStack_);
    ruleEditPage->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* reLay = new QVBoxLayout(ruleEditPage);
    reLay->setContentsMargins(0, 0, 0, 0);
    reLay->setSpacing(0);

    auto* reHead = new QFrame(ruleEditPage);
    reHead->setObjectName(QStringLiteral("RuleEditHead"));
    reHead->setStyleSheet(QStringLiteral(
        "QFrame#RuleEditHead { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
    auto* reHeadLay = new QHBoxLayout(reHead);
    reHeadLay->setContentsMargins(24, 14, 28, 14);
    reHeadLay->setSpacing(14);

    auto* reBack = new QPushButton(reHead);
    reBack->setFixedSize(36, 36);
    reBack->setCursor(Qt::PointingHandCursor);
    reBack->setToolTip(QStringLiteral("Kembali (Esc)"));
    reBack->setIcon(theme::makeIcon(theme::IconKind::Back));
    reBack->setIconSize(QSize(16, 16));
    reBack->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #F8FAFC; border: 1px solid #E2E8F0; border-radius: 18px; }"
        "QPushButton:hover { background-color: #EFF6FF; border-color: #BFDBFE; }"));
    connect(reBack, &QPushButton::clicked, this, &ConfigPage::backToTabs);

    auto* reTitleCol = new QVBoxLayout();
    reTitleCol->setSpacing(2);
    auto* reTitle = new QLabel(QStringLiteral("Edit Aturan Printer"), reHead);
    reTitle->setObjectName(QStringLiteral("CardTitle"));
    auto* reSub = new QLabel(QStringLiteral("Atur nama alias dan mode koneksi printer"), reHead);
    reSub->setObjectName(QStringLiteral("CardMeta"));
    reTitleCol->addWidget(reTitle);
    reTitleCol->addWidget(reSub);
    reHeadLay->addWidget(reBack);
    reHeadLay->addLayout(reTitleCol, 1);
    reLay->addWidget(reHead);

    ruleAliasEdit_ = new QLineEdit(ruleEditPage);
    ruleAliasEdit_->setFixedWidth(260);
    ruleModeCombo_ = new QComboBox(ruleEditPage);
    ruleModeCombo_->setFixedWidth(260);
    ruleModeCombo_->addItems({QStringLiteral("Virtual USB"), QStringLiteral("Network")});

    reLay->addWidget(makeSettingRow(
        QStringLiteral("Alias Printer"), QStringLiteral("Nama tampilan printer di daftar"), ruleAliasEdit_, ruleEditPage));
    reLay->addWidget(makeSettingRow(
        QStringLiteral("Mode Koneksi"), QStringLiteral("Pilih Virtual USB atau Network"), ruleModeCombo_, ruleEditPage));
    reLay->addStretch();

    ruleEditStatus_ = new QLabel(ruleEditPage);
    ruleEditStatus_->setContentsMargins(28, 10, 28, 10);
    ruleEditStatus_->setVisible(false);
    reLay->addWidget(ruleEditStatus_);

    auto* reSaveBtn = new QPushButton(QStringLiteral("Simpan Aturan"), ruleEditPage);
    reSaveBtn->setMinimumHeight(48);
    reSaveBtn->setCursor(Qt::PointingHandCursor);
    reSaveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #2563EB; color: #FFFFFF; border: none; border-radius: 0px; font-size: 14px; font-weight: 600; }"
        "QPushButton:hover { background-color: #1D4ED8; }"));
    connect(reSaveBtn, &QPushButton::clicked, this, &ConfigPage::onSaveRule);
    reLay->addWidget(reSaveBtn);

    viewStack_->addWidget(ruleEditPage);
    topLay->addWidget(viewStack_, 1);
    root->addWidget(topWrap, 1);

    // Edge-to-Edge Full-Width Bottom Save Bar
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
        "QPushButton { background-color: #2563EB; color: #FFFFFF; border: none; border-radius: 0px; font-size: 14px; font-weight: 600; }"
        "QPushButton:hover { background-color: #1D4ED8; }"
        "QPushButton:pressed { background-color: #1E40AF; }"));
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
        statusLabel_->clear();
    } else {
        setStatus(err, true);
    }
    rebuildRuleCards();
    refreshDbAndLogs();
}

void ConfigPage::backToTabs() {
    if (!authService_->isLoggedIn() || !authService_->isAdmin()) return;
    viewStack_->setCurrentIndex(1);
    bottomBar_->setVisible(true);
    emit breadcrumbChanged(QStringLiteral("Pengaturan  /  Konfigurasi"));
}

void ConfigPage::openRuleEdit(const printedge::services::printer::PrinterItem& item) {
    editRuleId_ = item.id;
    ruleAliasEdit_->setText(item.alias.isEmpty() ? item.product : item.alias);
    ruleModeCombo_->setCurrentIndex(item.isVirtualUsb ? 0 : 1);
    ruleEditStatus_->setVisible(false);
    bottomBar_->setVisible(false);
    viewStack_->setCurrentIndex(2);
    emit breadcrumbChanged(QStringLiteral("Pengaturan  /  Konfigurasi  /  Edit Aturan"));
}

void ConfigPage::kickPrinterLock(const QString& printerId) {
    QString err;
    if (!adminService_->kickLock(printerId, err)) {
        setStatus(err, true);
        return;
    }
    for (auto& p : printers_) {
        if (p.id == printerId) {
            p.locked = false;
            p.lockedBy.clear();
        }
    }
    rebuildRuleCards();
    setStatus(QStringLiteral("Lock dilepas."));
}

void ConfigPage::rebuildRuleCards() {
    while (rulesLayout_->count() > 0) {
        QLayoutItem* item = rulesLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (printers_.isEmpty()) {
        auto* emptyRow = new QFrame(this);
        emptyRow->setObjectName(QStringLiteral("EmptyRow"));
        emptyRow->setStyleSheet(QStringLiteral("QFrame#EmptyRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
        auto* lay = new QHBoxLayout(emptyRow);
        lay->setContentsMargins(28, 20, 28, 20);
        auto* empty = new QLabel(QStringLiteral("Tidak ada printer USB."), emptyRow);
        empty->setObjectName(QStringLiteral("CardMeta"));
        lay->addWidget(empty);
        rulesLayout_->addWidget(emptyRow);
        rulesLayout_->addStretch();
        return;
    }

    auto* headRow = new QFrame(this);
    headRow->setObjectName(QStringLiteral("RuleHead"));
    headRow->setStyleSheet(QStringLiteral(
        "QFrame#RuleHead { background-color: #F8FAFC; border: none; border-bottom: 1px solid #E2E8F0; }"
        "QFrame#RuleHead QLabel { background: transparent; border: none; }"));
    auto* headLay = new QHBoxLayout(headRow);
    headLay->setContentsMargins(28, 10, 28, 10);
    headLay->setSpacing(12);
    auto* hName = new QLabel(QStringLiteral("PRINTER"), headRow);
    hName->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.6px;"));
    auto* hMode = new QLabel(QStringLiteral("MODE"), headRow);
    hMode->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.6px;"));
    auto* hLock = new QLabel(QStringLiteral("STATUS LOCK"), headRow);
    hLock->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.6px;"));
    hLock->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    headLay->addWidget(hName, 2);
    headLay->addWidget(hMode, 1);
    headLay->addWidget(hLock);
    rulesLayout_->addWidget(headRow);

    for (const auto& p : printers_) {
        auto* rowFrame = new QFrame(this);
        rowFrame->setObjectName(QStringLiteral("RuleRow"));
        rowFrame->setCursor(Qt::PointingHandCursor);
        rowFrame->setProperty("printerId", p.id);
        rowFrame->installEventFilter(this);
        rowFrame->setContextMenuPolicy(Qt::CustomContextMenu);
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#RuleRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
            "QFrame#RuleRow:hover { background-color: #F8FAFC; }"
            "QFrame#RuleRow QLabel { background: transparent; border: none; }"));

        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 16, 28, 16);
        row->setSpacing(12);

        const QString displayName = p.alias.isEmpty() ? p.product : p.alias;
        auto* nameCol = new QVBoxLayout();
        nameCol->setSpacing(2);
        auto* nameLbl = new QLabel(displayName, rowFrame);
        nameLbl->setObjectName(QStringLiteral("CardTitle"));
        auto* idLbl = new QLabel(p.id, rowFrame);
        idLbl->setObjectName(QStringLiteral("CardMeta"));
        nameCol->addWidget(nameLbl);
        nameCol->addWidget(idLbl);

        auto* modeLbl = new QLabel(p.isVirtualUsb ? QStringLiteral("Virtual USB") : QStringLiteral("Network"), rowFrame);
        modeLbl->setStyleSheet(QStringLiteral("font-size: 13px; color: #334155; font-weight: 500;"));

        auto* lockLbl = new QLabel(
            p.locked ? QStringLiteral("Terkunci: %1").arg(p.lockedBy) : QStringLiteral("Bebas"), rowFrame);
        lockLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        lockLbl->setStyleSheet(p.locked
            ? QStringLiteral("color: #B45309; font-size: 12px; font-weight: 600;")
            : QStringLiteral("color: #059669; font-size: 12px; font-weight: 600;"));

        row->addLayout(nameCol, 2);
        row->addWidget(modeLbl, 1);
        row->addWidget(lockLbl);

        connect(rowFrame, &QWidget::customContextMenuRequested, this, [this, rowFrame, p](const QPoint& pos) {
            QMenu menu(this);
            menu.setStyleSheet(QStringLiteral(
                "QMenu { background-color: #FFFFFF; border: 1px solid #E2E8F0; padding: 4px; }"
                "QMenu::item { padding: 8px 16px; color: #0F172A; }"
                "QMenu::item:selected { background-color: #EFF6FF; color: #1D4ED8; }"));
            menu.addAction(QStringLiteral("Lihat Detail Printer"), this, [this, p]() { emit viewPrinterRequested(p); });
            menu.addAction(QStringLiteral("Edit Aturan Printer"), this, [this, p]() { openRuleEdit(p); });
            if (p.locked) {
                menu.addSeparator();
                menu.addAction(QStringLiteral("Paksa Lepas Lock (Kick)"), this, [this, id = p.id]() { kickPrinterLock(id); });
            }
            menu.exec(rowFrame->mapToGlobal(pos));
        });

        rulesLayout_->addWidget(rowFrame);
    }
    rulesLayout_->addStretch();
}

bool ConfigPage::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonDblClick) {
        const auto* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::LeftButton) {
            const QString id = watched->property("printerId").toString();
            for (const auto& p : printers_) {
                if (p.id == id) {
                    emit viewPrinterRequested(p);
                    return true;
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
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
            rowFrame->setObjectName(QStringLiteral("LogRow"));
            rowFrame->setStyleSheet(QStringLiteral(
                "QFrame#LogRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
            auto* row = new QHBoxLayout(rowFrame);
            row->setContentsMargins(28, 12, 28, 12);
            auto* info = new QLabel(
                QStringLiteral("%1 · %2 (%3 B)").arg(l.printerId, l.clientName).arg(l.bytesCount), rowFrame);
            info->setObjectName(QStringLiteral("CardMeta"));
            const bool ok = (l.status == QStringLiteral("ok"));
            auto* st = new QLabel(ok ? QStringLiteral("ok") : l.status, rowFrame);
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

    for (const auto& p : printers_) {
        printedge::services::admin::PrinterRuleItem rule;
        rule.printerId = p.id;
        rule.alias = p.alias;
        rule.isVirtualUsb = p.isVirtualUsb;
        cfg.rules.append(rule);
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

    const QString newAlias = ruleAliasEdit_->text().trimmed();
    const bool newUsb = (ruleModeCombo_->currentIndex() == 0);

    for (auto& p : printers_) {
        printedge::services::admin::PrinterRuleItem rule;
        rule.printerId = p.id;
        if (p.id == editRuleId_) {
            rule.alias = newAlias;
            rule.isVirtualUsb = newUsb;
        } else {
            rule.alias = p.alias;
            rule.isVirtualUsb = p.isVirtualUsb;
        }
        cfg.rules.append(rule);
    }

    QString err;
    if (!adminService_->updateConfig(cfg, err)) {
        ruleEditStatus_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
        ruleEditStatus_->setText(err);
        ruleEditStatus_->setVisible(true);
        return;
    }

    for (auto& p : printers_) {
        if (p.id == editRuleId_) {
            p.alias = newAlias;
            p.isVirtualUsb = newUsb;
        }
    }
    rebuildRuleCards();
    backToTabs();
    setStatus(QStringLiteral("Aturan printer tersimpan."));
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
    statusLabel_->setStyleSheet(isError
        ? QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;")
        : QStringLiteral("color: #047857; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
    statusLabel_->setText(msg);
    statusLabel_->setVisible(!msg.isEmpty());
}

} // namespace printedge::ui::pages
