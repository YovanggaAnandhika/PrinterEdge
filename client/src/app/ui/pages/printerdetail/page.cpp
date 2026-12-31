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
        "QFrame#PageHead { background: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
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
        "QPushButton { background-color: #F8FAFC; border: 1px solid #E2E8F0; border-radius: 18px; }"
        "QPushButton:hover { background-color: #EFF6FF; border-color: #BFDBFE; }"));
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
        "QFrame { background-color: #F8FAFC; border: none; border-bottom: 1px solid #E2E8F0; }"));
    auto* infoHeadLay = new QHBoxLayout(infoHead);
    infoHeadLay->setContentsMargins(28, 10, 28, 10);
    auto* infoTitle = new QLabel(QStringLiteral("INFORMASI PERANGKAT"), infoHead);
    infoTitle->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.8px;"));
    infoHeadLay->addWidget(infoTitle);
    body->addWidget(infoHead);

    auto* metaContainer = new QWidget(scrollContent);
    metaGrid_ = new QGridLayout(metaContainer);
    metaGrid_->setContentsMargins(0, 0, 0, 0);
    metaGrid_->setSpacing(0);
    body->addWidget(metaContainer);

    auto* actionHead = new QFrame(scrollContent);
    actionHead->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #F8FAFC; border: none; border-bottom: 1px solid #E2E8F0; }"));
    auto* actionHeadLay = new QHBoxLayout(actionHead);
    actionHeadLay->setContentsMargins(28, 10, 28, 10);
    auto* actionTitle = new QLabel(QStringLiteral("AKSI PERANGKAT"), actionHead);
    actionTitle->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.8px;"));
    actionHeadLay->addWidget(actionTitle);
    body->addWidget(actionHead);

    auto* actionsContainer = new QWidget(scrollContent);
    actionsGrid_ = new QGridLayout(actionsContainer);
    actionsGrid_->setContentsMargins(0, 0, 0, 0);
    actionsGrid_->setSpacing(0);
    body->addWidget(actionsContainer);

    pdfSection_ = new QWidget(scrollContent);
    auto* pdfSecLay = new QVBoxLayout(pdfSection_);
    pdfSecLay->setContentsMargins(0, 0, 0, 0);
    pdfSecLay->setSpacing(0);

    auto* pdfHead = new QFrame(pdfSection_);
    pdfHead->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #F8FAFC; border: none; border-bottom: 1px solid #E2E8F0; }"));
    auto* pdfHeadLay = new QHBoxLayout(pdfHead);
    pdfHeadLay->setContentsMargins(28, 10, 28, 10);
    auto* pdfTitle = new QLabel(QStringLiteral("HASIL CETAK PDF"), pdfHead);
    pdfTitle->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.8px;"));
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
    const QVector<MetaEntry> entries = {
        {QStringLiteral("ID PERANGKAT"), printer_.id},
        {QStringLiteral("MANUFAKTUR"), printer_.manufacturer},
        {QStringLiteral("VID : PID"), vidPid},
        {QStringLiteral("BUS / PORT"), printer_.busId},
        {QStringLiteral("MODE KONEKSI"), modeText},
        {QStringLiteral("STATUS HARDWARE"), hardwareSummary_},
    };

    const int metaCols = 3;
    for (int i = 0; i < entries.size(); ++i) {
        const int r = i / metaCols;
        const int c = i % metaCols;
        const bool isLastCol = (c == metaCols - 1);
        auto* cell = new QFrame(this);
        cell->setStyleSheet(QStringLiteral(
            "QFrame { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; border-right: %1; border-radius: 0px; }"
            "QFrame QLabel { background: transparent; border: none; }")
            .arg(isLastCol ? QStringLiteral("none") : QStringLiteral("1px solid #E2E8F0")));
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
                "QPushButton { background-color: #ECFDF5; border: none; border-right: 1px solid #E2E8F0; border-bottom: 1px solid #E2E8F0; border-radius: 0px; text-align: left; }"
                "QPushButton:hover { background-color: #D1FAE5; }"
                "QPushButton:pressed { background-color: #A7F3D0; }"
                "QPushButton QLabel { background: transparent; border: none; }")
            : QStringLiteral(
                "QPushButton { background-color: #FFFFFF; border: none; border-right: 1px solid #E2E8F0; border-bottom: 1px solid #E2E8F0; border-radius: 0px; text-align: left; }"
                "QPushButton:hover { background-color: #F8FAFC; }"
                "QPushButton:pressed { background-color: #EFF6FF; }"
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
                    "QPushButton { background-color: #ECFDF5; border: none; border-bottom: 1px solid #E2E8F0; border-radius: 0px; text-align: left; }"
                    "QPushButton:hover { background-color: #D1FAE5; }"
                    "QPushButton:pressed { background-color: #A7F3D0; }"
                    "QPushButton QLabel { background: transparent; border: none; }")
                : QStringLiteral(
                    "QPushButton { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; border-radius: 0px; text-align: left; }"
                    "QPushButton:hover { background-color: #F8FAFC; }"
                    "QPushButton:pressed { background-color: #EFF6FF; }"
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
}

} // namespace printedge::ui::pages
