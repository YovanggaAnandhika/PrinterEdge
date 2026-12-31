#include "app/ui/pages/config/database.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>

namespace printedge::ui::pages {

ConfigDatabaseTab::ConfigDatabaseTab(printedge::services::logs::LogService* logService,
                                     printedge::services::admin::AdminService* adminService,
                                     QWidget* parent)
    : QWidget(parent), logService_(logService), adminService_(adminService) {
    auto* dbLay = new QVBoxLayout(this);
    dbLay->setContentsMargins(0, 0, 0, 0);
    dbLay->setSpacing(0);

    auto* dbBar = new QFrame(this);
    dbBar->setObjectName(QStringLiteral("DbBar"));
    dbBar->setStyleSheet(QStringLiteral(
        "QFrame#DbBar { background-color: #F8FAFC; border: none; border-bottom: 1px solid #E2E8F0; }"));
    auto* dbRow = new QHBoxLayout(dbBar);
    dbRow->setContentsMargins(28, 12, 28, 12);
    dbRow->setSpacing(16);

    driverLbl_ = new QLabel(QStringLiteral("Driver: sqlite"), dbBar);
    driverLbl_->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 600; color: #1D4ED8;"));
    migLbl_ = new QLabel(QStringLiteral("Migrasi: 0"), dbBar);
    migLbl_->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 600; color: #059669;"));
    logLbl_ = new QLabel(QStringLiteral("Log: 0"), dbBar);
    logLbl_->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 600; color: #64748B;"));

    auto* seedBtn = new QPushButton(dbBar);
    seedBtn->setObjectName(QStringLiteral("IconBtn"));
    seedBtn->setIcon(theme::makeIcon(theme::IconKind::Refresh));
    seedBtn->setIconSize(QSize(16, 16));
    seedBtn->setToolTip(QStringLiteral("Jalankan Seeder"));
    connect(seedBtn, &QPushButton::clicked, this, &ConfigDatabaseTab::onRunSeed);

    dbRow->addWidget(driverLbl_);
    dbRow->addWidget(migLbl_);
    dbRow->addWidget(logLbl_);
    dbRow->addStretch();
    dbRow->addWidget(seedBtn);
    dbLay->addWidget(dbBar);

    auto* logsScroll = new QScrollArea(this);
    logsScroll->setFrameShape(QFrame::NoFrame);
    logsScroll->setWidgetResizable(true);
    auto* logsContent = new QWidget(logsScroll);
    logsContent->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    logsLayout_ = new QVBoxLayout(logsContent);
    logsLayout_->setContentsMargins(0, 0, 0, 0);
    logsLayout_->setSpacing(0);
    logsScroll->setWidget(logsContent);
    dbLay->addWidget(logsScroll, 1);
}

void ConfigDatabaseTab::refresh() {
    printedge::services::admin::DbStatusData db;
    QString err;
    if (adminService_->getDbStatus(db, err)) {
        driverLbl_->setText(QStringLiteral("Driver: %1").arg(db.driver));
        migLbl_->setText(QStringLiteral("Migrasi: %1").arg(db.migrationsApplied));
        logLbl_->setText(QStringLiteral("Log: %1").arg(db.totalLogs));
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

void ConfigDatabaseTab::onRunSeed() {
    QString err;
    if (!adminService_->runSeed(false, err)) {
        emit statusMessage(err, true);
        return;
    }
    refresh();
    emit statusMessage(QStringLiteral("Seeder berhasil dijalankan."), false);
}

} // namespace printedge::ui::pages
