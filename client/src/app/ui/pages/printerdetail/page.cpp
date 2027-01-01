#include "app/ui/pages/printerdetail/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace printedge::ui::pages {

PrinterDetailPage::PrinterDetailPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* pageHead = new QFrame(this);
    pageHead->setObjectName(QStringLiteral("PageHead"));
    pageHead->setStyleSheet(QStringLiteral(
        "QFrame#PageHead { background: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* headLay = new QHBoxLayout(pageHead);
    headLay->setContentsMargins(24, 16, 28, 16);
    headLay->setSpacing(14);

    auto* backBtn = new QPushButton(pageHead);
    backBtn->setFixedSize(36, 36);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setToolTip(QStringLiteral("Kembali ke Daftar Printer (Esc)"));
    backBtn->setIcon(theme::makeIcon(theme::IconKind::Back));
    backBtn->setIconSize(QSize(16, 16));
    backBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; }"
        "QPushButton:hover { background-color: #E2E8F0; }"));
    connect(backBtn, &QPushButton::clicked, this, &PrinterDetailPage::backRequested);

    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    titleLabel_ = new QLabel(QStringLiteral("Printer"), pageHead);
    titleLabel_->setObjectName(QStringLiteral("PageTitle"));
    subLabel_ = new QLabel(QStringLiteral("-"), pageHead);
    subLabel_->setObjectName(QStringLiteral("PageSub"));
    titleCol->addWidget(titleLabel_);
    titleCol->addWidget(subLabel_);

    statusLabel_ = new QLabel(pageHead);
    statusLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusLabel_->setStyleSheet(QStringLiteral("background: transparent; border: none; font-size: 12px; font-weight: 600;"));

    headLay->addWidget(backBtn);
    headLay->addLayout(titleCol, 1);
    headLay->addWidget(statusLabel_);
    root->addWidget(pageHead);

    auto* scroll = new QScrollArea(this);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border: none;"));
    auto* scrollContent = new QWidget(scroll);
    scrollContent->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* body = new QVBoxLayout(scrollContent);
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(0);

    auto* infoHead = new QFrame(scrollContent);
    infoHead->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #F5F5F0; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* infoHeadLay = new QHBoxLayout(infoHead);
    infoHeadLay->setContentsMargins(28, 10, 28, 10);
    auto* infoTitle = new QLabel(QStringLiteral("INFORMASI PERANGKAT"), infoHead);
    infoTitle->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; font-size: 11px; font-weight: 800; color: #0F172A; letter-spacing: 0.8px;"));
    infoHeadLay->addWidget(infoTitle);
    body->addWidget(infoHead);

    auto* metaContainer = new QWidget(scrollContent);
    metaGrid_ = new QGridLayout(metaContainer);
    metaGrid_->setContentsMargins(0, 0, 0, 0);
    metaGrid_->setSpacing(0);
    body->addWidget(metaContainer);

    auto* actionHead = new QFrame(scrollContent);
    actionHead->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #F5F5F0; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* actionHeadLay = new QHBoxLayout(actionHead);
    actionHeadLay->setContentsMargins(28, 10, 28, 10);
    auto* actionTitle = new QLabel(QStringLiteral("AKSI PERANGKAT"), actionHead);
    actionTitle->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; font-size: 11px; font-weight: 800; color: #0F172A; letter-spacing: 0.8px;"));
    actionHeadLay->addWidget(actionTitle);
    body->addWidget(actionHead);

    auto* actionsContainer = new QWidget(scrollContent);
    actionsGrid_ = new QGridLayout(actionsContainer);
    actionsGrid_->setContentsMargins(0, 0, 0, 0);
    actionsGrid_->setSpacing(0);
    body->addWidget(actionsContainer);

    auto* jobsHead = new QFrame(scrollContent);
    jobsHead->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #F5F5F0; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* jobsHeadLay = new QHBoxLayout(jobsHead);
    jobsHeadLay->setContentsMargins(28, 8, 28, 8);
    auto* jobsTitle = new QLabel(QStringLiteral("ANTRIAN & RIWAYAT JOB"), jobsHead);
    jobsTitle->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; font-size: 11px; font-weight: 800; color: #0F172A; letter-spacing: 0.8px;"));
    auto* clearJobsBtn = new QPushButton(QStringLiteral("Bersihkan Selesai"), jobsHead);
    clearJobsBtn->setObjectName(QStringLiteral("SecondaryBtn"));
    clearJobsBtn->setCursor(Qt::PointingHandCursor);
    connect(clearJobsBtn, &QPushButton::clicked, this, [this]() {
        if (!printer_.id.isEmpty()) emit clearCompletedJobsRequested(printer_.id);
    });
    jobsHeadLay->addWidget(jobsTitle);
    jobsHeadLay->addStretch();
    jobsHeadLay->addWidget(clearJobsBtn);
    body->addWidget(jobsHead);

    auto* jobsWrap = new QWidget(scrollContent);
    jobsLayout_ = new QVBoxLayout(jobsWrap);
    jobsLayout_->setContentsMargins(0, 0, 0, 0);
    jobsLayout_->setSpacing(0);
    body->addWidget(jobsWrap);

    pdfSection_ = new QWidget(scrollContent);
    auto* pdfSecLay = new QVBoxLayout(pdfSection_);
    pdfSecLay->setContentsMargins(0, 0, 0, 0);
    pdfSecLay->setSpacing(0);

    auto* pdfHead = new QFrame(pdfSection_);
    pdfHead->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #F5F5F0; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* pdfHeadLay = new QHBoxLayout(pdfHead);
    pdfHeadLay->setContentsMargins(28, 10, 28, 10);
    auto* pdfTitle = new QLabel(QStringLiteral("HASIL CETAK PDF"), pdfHead);
    pdfTitle->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; font-size: 11px; font-weight: 800; color: #0F172A; letter-spacing: 0.8px;"));
    pdfHeadLay->addWidget(pdfTitle);
    pdfSecLay->addWidget(pdfHead);

    auto* pdfListWrap = new QWidget(pdfSection_);
    pdfLayout_ = new QVBoxLayout(pdfListWrap);
    pdfLayout_->setContentsMargins(0, 0, 0, 0);
    pdfLayout_->setSpacing(0);
    pdfSecLay->addWidget(pdfListWrap);
    pdfSection_->setVisible(false);
    body->addWidget(pdfSection_);

    body->addStretch();
    scroll->setWidget(scrollContent);
    root->addWidget(scroll, 1);

    feedbackLabel_ = new QLabel(this);
    feedbackLabel_->setContentsMargins(28, 12, 28, 12);
    feedbackLabel_->setVisible(false);
    root->addWidget(feedbackLabel_);
}

void PrinterDetailPage::setPrinter(const printedge::services::printer::PrinterItem& printer) {
    printer_ = printer;
    hardwareSummary_ = QStringLiteral("Memeriksa...");
    feedbackLabel_->setVisible(false);
    rebuildContent();
}

void PrinterDetailPage::setInstalled(bool installed) {
    installed_ = installed;
    rebuildContent();
}

void PrinterDetailPage::setHardwareStatus(const printedge::services::printer::HardwareStatusItem& status) {
    hardwareSummary_ = status.summary.isEmpty() ? QStringLiteral("Tidak diketahui") : status.summary;
    rebuildContent();
}

void PrinterDetailPage::setPdfOutputs(const QVector<printedge::services::printer::PdfOutputItem>& files) {
    pdfFiles_ = files;
    rebuildContent();
}

void PrinterDetailPage::setJobs(const QVector<printedge::services::jobs::PrintJobItem>& jobs) {
    jobs_ = jobs;
    rebuildJobs();
}

void PrinterDetailPage::upsertJob(const printedge::services::jobs::PrintJobItem& job) {
    if (job.printerId != printer_.id) return;
    for (int i = 0; i < jobs_.size(); ++i) {
        if (jobs_[i].id == job.id) {
            jobs_[i] = job;
            rebuildJobs();
            return;
        }
    }
    jobs_.prepend(job);
    if (jobs_.size() > 30) jobs_.resize(30);
    rebuildJobs();
}

void PrinterDetailPage::setFeedback(const QString& message, bool isError) {
    feedbackLabel_->setStyleSheet(isError
        ? QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;")
        : QStringLiteral("color: #047857; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
    feedbackLabel_->setText(message);
    feedbackLabel_->setVisible(!message.isEmpty());
}

void PrinterDetailPage::rebuildContent() {
    const QString displayName = printer_.alias.isEmpty() ? printer_.product : printer_.alias;
    const QString vidPid = QStringLiteral("%1:%2")
                               .arg(printer_.vendorId, 4, 16, QChar('0'))
                               .arg(printer_.productId, 4, 16, QChar('0'));
    const QString modeText = printer_.isVirtualUsb ? QStringLiteral("Virtual USB") : QStringLiteral("Network");
    const QString stateText = printer_.locked ? QStringLiteral("Locked: %1").arg(printer_.lockedBy) : QStringLiteral("Tersedia");

    titleLabel_->setText(displayName);
    subLabel_->setText(QStringLiteral("%1 · %2 · %3").arg(printer_.manufacturer, vidPid, printer_.busId));
    statusLabel_->setText(QStringLiteral("%1 — %2").arg(modeText, stateText));
    statusLabel_->setStyleSheet(printer_.locked
        ? QStringLiteral("background: transparent; border: none; color: #B45309; font-size: 12px; font-weight: 600;")
        : QStringLiteral("background: transparent; border: none; color: #059669; font-size: 12px; font-weight: 600;"));

    while (metaGrid_->count() > 0) {
        QLayoutItem* item = metaGrid_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    while (actionsGrid_->count() > 0) {
        QLayoutItem* item = actionsGrid_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    struct MetaEntry { QString key; QString val; };
    const QString protoText = printer_.protocols.isEmpty()
        ? QStringLiteral("RAW")
        : printer_.protocols.join(QStringLiteral(" · "));

    const QVector<MetaEntry> entries = {
        {QStringLiteral("ID PERANGKAT"), printer_.id},
        {QStringLiteral("MANUFAKTUR"), printer_.manufacturer},
        {QStringLiteral("VID : PID"), vidPid},
        {QStringLiteral("BUS / PORT"), printer_.busId},
        {QStringLiteral("MODE KONEKSI"), modeText},
        {QStringLiteral("STATUS HARDWARE"), hardwareSummary_},
        {QStringLiteral("PROTOKOL DIDUKUNG"), protoText},
        {QStringLiteral("IEEE 1284 ID"), printer_.ieee1284Id.isEmpty() ? QStringLiteral("-") : printer_.ieee1284Id},
        {QStringLiteral("RAW PORT"), QString::number(printer_.rawPort)},
    };

    const int metaCols = 3;
    for (int i = 0; i < entries.size(); ++i) {
        const int r = i / metaCols;
        const int c = i % metaCols;
        const bool isLastCol = (c == metaCols - 1);
        auto* cell = new QFrame(this);
        cell->setStyleSheet(QStringLiteral(
            "QFrame { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; border-right: %1; border-radius: 0px; }"
            "QFrame QLabel { background: transparent; border: none; }")
            .arg(isLastCol ? QStringLiteral("none") : QStringLiteral("2px solid #0F172A")));
        auto* cellLay = new QVBoxLayout(cell);
        cellLay->setContentsMargins(28, 16, 20, 16);
        cellLay->setSpacing(4);
        auto* kLbl = new QLabel(entries[i].key, cell);
        kLbl->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 600; color: #64748B; letter-spacing: 0.5px;"));
        auto* vLbl = new QLabel(entries[i].val.isEmpty() ? QStringLiteral("-") : entries[i].val, cell);
        vLbl->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600; color: #0F172A;"));
        vLbl->setWordWrap(true);
        cellLay->addWidget(kLbl);
        cellLay->addWidget(vLbl);
        metaGrid_->addWidget(cell, r, c);
        metaGrid_->setColumnStretch(c, 1);
    }

    auto makeTile = [&](const QString& title, const QString& desc, theme::IconKind iconKind,
                        const QColor& iconColor, bool active, auto onClick) -> QPushButton* {
        auto* tile = new QPushButton(this);
        tile->setMinimumHeight(156);
        tile->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
        tile->setCursor(Qt::PointingHandCursor);
        tile->setStyleSheet(active
            ? QStringLiteral(
                "QPushButton { background-color: #D1FAE5; border: none; border-right: 2px solid #0F172A; border-bottom: 2px solid #0F172A; border-radius: 0px; text-align: left; }"
                "QPushButton:hover { background-color: #A7F3D0; }"
                "QPushButton:pressed { background-color: #6EE7B7; }"
                "QPushButton QLabel { background: transparent; border: none; }")
            : QStringLiteral(
                "QPushButton { background-color: #FFFFFF; border: none; border-right: 2px solid #0F172A; border-bottom: 2px solid #0F172A; border-radius: 0px; text-align: left; }"
                "QPushButton:hover { background-color: #F1F5F9; }"
                "QPushButton:pressed { background-color: #E2E8F0; }"
                "QPushButton QLabel { background: transparent; border: none; }"));

        auto* lay = new QVBoxLayout(tile);
        lay->setContentsMargins(28, 22, 24, 24);
        lay->setSpacing(8);

        auto* iconLbl = new QLabel(tile);
        iconLbl->setFixedSize(28, 28);
        iconLbl->setPixmap(theme::makeIcon(iconKind, iconColor).pixmap(22, 22));

        auto* tLbl = new QLabel(title, tile);
        tLbl->setStyleSheet(active
            ? QStringLiteral("font-size: 14px; font-weight: 600; color: #065F46;")
            : QStringLiteral("font-size: 14px; font-weight: 600; color: #0F172A;"));

        auto* dLbl = new QLabel(desc, tile);
        dLbl->setStyleSheet(active
            ? QStringLiteral("font-size: 12px; color: #047857;")
            : QStringLiteral("font-size: 12px; color: #64748B;"));
        dLbl->setWordWrap(true);
        dLbl->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);

        lay->addWidget(iconLbl);
        lay->addWidget(tLbl);
        lay->addWidget(dLbl);
        lay->addStretch();

        connect(tile, &QPushButton::clicked, this, onClick);
        return tile;
    };

    QVector<QPushButton*> tiles;
    tiles.append(makeTile(
        installed_ ? QStringLiteral("Printer Jaringan Terpasang") : QStringLiteral("Pasang Printer Jaringan"),
        installed_ ? QStringLiteral("Printer aktif di OS. Klik untuk melepas dari jaringan.")
                   : QStringLiteral("Daftarkan printer ini ke sistem operasi laptop melalui jaringan."),
        theme::IconKind::Network,
        QColor(installed_ ? QStringLiteral("#059669") : QStringLiteral("#2563EB")),
        installed_,
        [this]() { emit addNetworkRequested(printer_); }));

    tiles.append(makeTile(
        QStringLiteral("Uji Cetak (Test Print)"),
        QStringLiteral("Kirim halaman uji cetak untuk memastikan printer merespons."),
        theme::IconKind::TestPrint,
        QColor(QStringLiteral("#0F172A")),
        false,
        [this]() { emit testPrintRequested(printer_); }));

    if (printer_.isVirtualUsb) {
        tiles.append(makeTile(
            QStringLiteral("Hubungkan Virtual USB"),
            QStringLiteral("Pasang perangkat USB virtual secara langsung ke laptop ini."),
            theme::IconKind::Usb,
            QColor(QStringLiteral("#2563EB")),
            false,
            [this]() { emit attachUsbRequested(printer_); }));

        tiles.append(makeTile(
            QStringLiteral("Lepas Virtual USB"),
            QStringLiteral("Lepaskan lock perangkat USB virtual agar bisa dipakai klien lain."),
            theme::IconKind::Detach,
            QColor(QStringLiteral("#475569")),
            false,
            [this]() { emit detachUsbRequested(printer_); }));
    }

    tiles.append(makeTile(
        QStringLiteral("Periksa Status Hardware"),
        QStringLiteral("Baca status aktual kertas, cover, dan kesiapan perangkat dari STB."),
        theme::IconKind::Refresh,
        QColor(QStringLiteral("#475569")),
        false,
        [this]() { emit refreshHardwareRequested(printer_.id); }));

    const int actionCols = 2;
    for (int i = 0; i < tiles.size(); ++i) {
        const int r = i / actionCols;
        const int c = i % actionCols;
        if (c == actionCols - 1) {
            const bool isActiveTile = (i == 0 && installed_);
            tiles[i]->setStyleSheet(isActiveTile
                ? QStringLiteral(
                    "QPushButton { background-color: #D1FAE5; border: none; border-bottom: 2px solid #0F172A; border-radius: 0px; text-align: left; }"
                    "QPushButton:hover { background-color: #A7F3D0; }"
                    "QPushButton:pressed { background-color: #6EE7B7; }"
                    "QPushButton QLabel { background: transparent; border: none; }")
                : QStringLiteral(
                    "QPushButton { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; border-radius: 0px; text-align: left; }"
                    "QPushButton:hover { background-color: #F1F5F9; }"
                    "QPushButton:pressed { background-color: #E2E8F0; }"
                    "QPushButton QLabel { background: transparent; border: none; }"));
        }
        actionsGrid_->addWidget(tiles[i], r, c);
        actionsGrid_->setColumnStretch(c, 1);
    }

    const bool showPdfs = (printer_.id == QStringLiteral("virtual:pdf:001"));
    pdfSection_->setVisible(showPdfs);
    while (pdfLayout_->count() > 0) {
        QLayoutItem* item = pdfLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    if (showPdfs) {
        if (pdfFiles_.isEmpty()) {
            auto* emptyRow = new QFrame(pdfSection_);
            emptyRow->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0;"));
            auto* lay = new QHBoxLayout(emptyRow);
            lay->setContentsMargins(28, 16, 28, 16);
            auto* lbl = new QLabel(QStringLiteral("Belum ada file PDF tersimpan."), emptyRow);
            lbl->setObjectName(QStringLiteral("CardMeta"));
            lay->addWidget(lbl);
            pdfLayout_->addWidget(emptyRow);
        } else {
            for (const auto& f : pdfFiles_) {
                auto* rowFrame = new QFrame(pdfSection_);
                rowFrame->setObjectName(QStringLiteral("PdfRow"));
                rowFrame->setStyleSheet(QStringLiteral(
                    "QFrame#PdfRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
                    "QFrame#PdfRow:hover { background-color: #F8FAFC; }"));
                auto* row = new QHBoxLayout(rowFrame);
                row->setContentsMargins(28, 14, 28, 14);
                row->setSpacing(12);
                auto* nameLbl = new QLabel(f.filename, rowFrame);
                nameLbl->setObjectName(QStringLiteral("CardTitle"));
                auto* sizeLbl = new QLabel(QStringLiteral("%1 B").arg(f.sizeBytes), rowFrame);
                sizeLbl->setObjectName(QStringLiteral("CardMeta"));
                auto* openBtn = new QPushButton(QStringLiteral("Unduh & Buka"), rowFrame);
                openBtn->setObjectName(QStringLiteral("SecondaryBtn"));
                openBtn->setCursor(Qt::PointingHandCursor);
                connect(openBtn, &QPushButton::clicked, this, [this, fn = f.filename]() {
                    emit downloadPdfRequested(fn);
                });
                row->addWidget(nameLbl, 1);
                row->addWidget(sizeLbl);
                row->addWidget(openBtn);
                pdfLayout_->addWidget(rowFrame);
            }
        }
    }
    rebuildJobs();
}

void PrinterDetailPage::rebuildJobs() {
    while (jobsLayout_->count() > 0) {
        QLayoutItem* item = jobsLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (jobs_.isEmpty()) {
        auto* emptyRow = new QFrame(this);
        emptyRow->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0;"));
        auto* lay = new QHBoxLayout(emptyRow);
        lay->setContentsMargins(28, 16, 28, 16);
        auto* lbl = new QLabel(QStringLiteral("Belum ada antrian atau riwayat cetak untuk printer ini."), emptyRow);
        lbl->setObjectName(QStringLiteral("CardMeta"));
        lay->addWidget(lbl);
        jobsLayout_->addWidget(emptyRow);
        return;
    }

    for (const auto& j : jobs_) {
        auto* rowFrame = new QFrame(this);
        rowFrame->setObjectName(QStringLiteral("JobRow"));
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#JobRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
            "QFrame#JobRow:hover { background-color: #F8FAFC; }"));
        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 12, 28, 12);
        row->setSpacing(12);

        auto* infoCol = new QVBoxLayout();
        infoCol->setSpacing(2);
        auto* tLbl = new QLabel(QStringLiteral("#%1 · %2").arg(j.id).arg(j.title), rowFrame);
        tLbl->setObjectName(QStringLiteral("CardTitle"));
        QString sub = QStringLiteral("%1 · %2").arg(j.clientName, j.format);
        if (!j.errorMessage.isEmpty()) sub += QStringLiteral(" · ") + j.errorMessage;
        auto* sLbl = new QLabel(sub, rowFrame);
        sLbl->setObjectName(QStringLiteral("CardMeta"));
        infoCol->addWidget(tLbl);
        infoCol->addWidget(sLbl);

        auto* stLbl = new QLabel(j.status.toUpper(), rowFrame);
        const QString stColor = (j.status == QStringLiteral("completed"))
            ? QStringLiteral("#047857")
            : (j.status == QStringLiteral("failed") || j.status == QStringLiteral("cancelled"))
                ? QStringLiteral("#DC2626")
                : QStringLiteral("#0F172A");
        stLbl->setStyleSheet(QStringLiteral(
            "background: transparent; border: none; font-size: 11px; font-weight: 800; color: %1;")
            .arg(stColor));

        row->addLayout(infoCol, 1);
        row->addWidget(stLbl);

        if (j.status == QStringLiteral("queued") || j.status == QStringLiteral("printing")) {
            auto* cancelBtn = new QPushButton(QStringLiteral("Batalkan"), rowFrame);
            cancelBtn->setObjectName(QStringLiteral("SecondaryBtn"));
            cancelBtn->setCursor(Qt::PointingHandCursor);
            connect(cancelBtn, &QPushButton::clicked, this, [this, id = j.id]() {
                emit cancelJobRequested(id);
            });
            row->addWidget(cancelBtn);
        } else {
            auto* retryBtn = new QPushButton(QStringLiteral("Cetak Ulang"), rowFrame);
            retryBtn->setObjectName(QStringLiteral("SecondaryBtn"));
            retryBtn->setCursor(Qt::PointingHandCursor);
            connect(retryBtn, &QPushButton::clicked, this, [this, id = j.id]() {
                emit retryJobRequested(id);
            });
            row->addWidget(retryBtn);
        }

        jobsLayout_->addWidget(rowFrame);
    }
}

} // namespace printedge::ui::pages
