#include "app/ui/pages/printers/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>

namespace printedge::ui::pages {

PrintersPage::PrintersPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* pageHead = new QFrame(this);
    pageHead->setObjectName(QStringLiteral("PageHead"));
    pageHead->setStyleSheet(QStringLiteral("QFrame#PageHead { background: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* headLay = new QVBoxLayout(pageHead);
    headLay->setContentsMargins(28, 16, 28, 14);
    headLay->setSpacing(2);
    auto* hTitle = new QLabel(QStringLiteral("Printer"), pageHead);
    hTitle->setObjectName(QStringLiteral("PageTitle"));
    subLabel_ = new QLabel(QStringLiteral("Perangkat & Antrian"), pageHead);
    subLabel_->setObjectName(QStringLiteral("PageSub"));
    headLay->addWidget(hTitle);
    headLay->addWidget(subLabel_);
    root->addWidget(pageHead);

    auto* scroll = new QScrollArea(this);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border: none;"));
    auto* scrollContent = new QWidget(scroll);
    scrollContent->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    cardsLayout_ = new QVBoxLayout(scrollContent);
    cardsLayout_->setContentsMargins(0, 0, 0, 0);
    cardsLayout_->setSpacing(0);
    scroll->setWidget(scrollContent);

    root->addWidget(scroll, 1);

    feedbackLabel_ = new QLabel(this);
    feedbackLabel_->setContentsMargins(28, 10, 28, 10);
    feedbackLabel_->setVisible(false);
    root->addWidget(feedbackLabel_);

    rebuildCards();
}

void PrintersPage::setServerContext(const QString& serverLabel) {
    subLabel_->setText(serverLabel);
}

void PrintersPage::setPrinters(const QVector<printedge::services::printer::PrinterItem>& printers) {
    printers_ = printers;
    rebuildCards();
}

void PrintersPage::setInstalledPrinters(const QSet<QString>& ids) {
    installedPrinters_ = ids;
    rebuildCards();
}

void PrintersPage::setFeedback(const QString& message, bool isError) {
    feedbackLabel_->setStyleSheet(isError ? QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;")
                                          : QStringLiteral("color: #047857; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
    feedbackLabel_->setText(message);
    feedbackLabel_->setVisible(!message.isEmpty());
}

void PrintersPage::rebuildCards() {
    while (cardsLayout_->count() > 0) {
        QLayoutItem* item = cardsLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (printers_.isEmpty()) {
        auto* emptyRow = new QFrame(this);
        emptyRow->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border-bottom: 2px solid #0F172A;"));
        auto* lay = new QVBoxLayout(emptyRow);
        lay->setContentsMargins(28, 20, 28, 20);
        auto* msg = new QLabel(QStringLiteral("Tidak ada printer USB."), emptyRow);
        msg->setObjectName(QStringLiteral("CardMeta"));
        lay->addWidget(msg);
        cardsLayout_->addWidget(emptyRow);
        cardsLayout_->addStretch();
        return;
    }

    for (const auto& p : printers_) {
        auto* rowFrame = new QFrame(this);
        rowFrame->setObjectName(QStringLiteral("PrinterRow"));
        rowFrame->setMinimumHeight(84);
        rowFrame->setCursor(Qt::PointingHandCursor);
        rowFrame->setProperty("printerId", p.id);
        rowFrame->installEventFilter(this);
        rowFrame->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(rowFrame, &QWidget::customContextMenuRequested, this, [this, rowFrame, p](const QPoint& pos) {
            QMenu menu(this);
            menu.setStyleSheet(QStringLiteral(
                "QMenu { background-color: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; padding: 0px; }"
                "QMenu::item { padding: 10px 20px; color: #0F172A; font-weight: 700; }"
                "QMenu::item:selected { background-color: #0F172A; color: #FFFFFF; }"
                "QMenu::separator { height: 2px; background-color: #0F172A; margin: 0px; }"));
            menu.addAction(QStringLiteral("Lihat Detail Printer"), this, [this, p]() { emit printerSelected(p); });
            menu.addSeparator();
            menu.addAction(installedPrinters_.contains(p.id)
                               ? QStringLiteral("Lepas Printer Jaringan")
                               : QStringLiteral("Pasang Printer Jaringan"),
                           this, [this, p]() { emit addNetworkRequested(p); });
            menu.addAction(QStringLiteral("Uji Cetak (Test Print)"), this, [this, p]() { emit testPrintRequested(p); });
            if (p.isVirtualUsb) {
                menu.addSeparator();
                menu.addAction(QStringLiteral("Hubungkan Virtual USB"), this, [this, p]() { emit attachUsbRequested(p); });
                menu.addAction(QStringLiteral("Lepas Virtual USB"), this, [this, p]() { emit detachUsbRequested(p); });
            }
            menu.exec(rowFrame->mapToGlobal(pos));
        });
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#PrinterRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"
            "QFrame#PrinterRow:hover { background-color: #F8FAFC; }"
            "QFrame#PrinterRow QLabel { background: transparent; border: none; }"));

        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 22, 28, 22);
        row->setSpacing(16);

        auto* iconLbl = new QLabel(rowFrame);
        iconLbl->setFixedSize(28, 28);
        iconLbl->setAlignment(Qt::AlignCenter);
        iconLbl->setPixmap(theme::makeIcon(theme::IconKind::Printer, QColor(QStringLiteral("#2563EB"))).pixmap(20, 20));
        row->addWidget(iconLbl);

        auto* infoCol = new QVBoxLayout();
        infoCol->setSpacing(3);
        const QString displayName = p.alias.isEmpty() ? p.product : p.alias;
        auto* nameLbl = new QLabel(displayName, rowFrame);
        nameLbl->setObjectName(QStringLiteral("CardTitle"));
        nameLbl->setStyleSheet(QStringLiteral("background: transparent; border: none; font-size: 14px; font-weight: 600; color: #0F172A;"));

        const QString vidPid = QStringLiteral("%1:%2")
                                   .arg(p.vendorId, 4, 16, QChar('0'))
                                   .arg(p.productId, 4, 16, QChar('0'));
        auto* metaLbl = new QLabel(
            QStringLiteral("%1 · %2 · %3").arg(p.manufacturer, vidPid, p.busId), rowFrame);
        metaLbl->setObjectName(QStringLiteral("CardMeta"));
        metaLbl->setStyleSheet(QStringLiteral("background: transparent; border: none; font-size: 12px; color: #64748B;"));
        infoCol->addWidget(nameLbl);
        infoCol->addWidget(metaLbl);
        row->addLayout(infoCol, 1);

        const QString modeText = p.isVirtualUsb ? QStringLiteral("Virtual USB") : QStringLiteral("Network");
        const QString stateText = p.locked ? QStringLiteral("Locked: %1").arg(p.lockedBy) : QStringLiteral("Tersedia");
        auto* statusLbl = new QLabel(QStringLiteral("%1 — %2").arg(modeText, stateText), rowFrame);
        statusLbl->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
        statusLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        statusLbl->setStyleSheet(
            p.locked ? QStringLiteral("background: transparent; border: none; color: #B45309; font-size: 12px; font-weight: 600; padding-right: 6px;")
                     : QStringLiteral("background: transparent; border: none; color: #059669; font-size: 12px; font-weight: 600; padding-right: 6px;"));

        row->addWidget(statusLbl);

        if (p.isVirtualUsb) {
            auto* attachBtn = new QPushButton(rowFrame);
            attachBtn->setFixedSize(34, 34);
            attachBtn->setStyleSheet(QStringLiteral(
                "QPushButton { background-color: #2563EB; border: none; border-radius: 8px; }"
                "QPushButton:hover { background-color: #1D4ED8; }"));
            attachBtn->setIcon(theme::makeIcon(theme::IconKind::Usb, QColor(QStringLiteral("#FFFFFF"))));
            attachBtn->setIconSize(QSize(16, 16));
            attachBtn->setToolTip(QStringLiteral("Hubungkan Virtual USB ke Laptop"));

            auto* detachBtn = new QPushButton(rowFrame);
            detachBtn->setObjectName(QStringLiteral("IconBtn"));
            detachBtn->setIcon(theme::makeIcon(theme::IconKind::Detach));
            detachBtn->setIconSize(QSize(16, 16));
            detachBtn->setToolTip(QStringLiteral("Lepas Virtual USB"));

            connect(attachBtn, &QPushButton::clicked, this, [this, p]() { emit attachUsbRequested(p); });
            connect(detachBtn, &QPushButton::clicked, this, [this, p]() { emit detachUsbRequested(p); });
            row->addWidget(attachBtn);
            row->addWidget(detachBtn);
        }

        const bool isInstalled = installedPrinters_.contains(p.id);
        auto* netBtn = new QPushButton(rowFrame);
        netBtn->setFixedSize(34, 34);
        if (isInstalled) {
            netBtn->setStyleSheet(QStringLiteral(
                "QPushButton { background-color: #10B981; border: 2px solid #0F172A; border-radius: 0px; }"
                "QPushButton:hover { background-color: #059669; }"));
        } else {
            netBtn->setObjectName(QStringLiteral("IconBtn"));
        }
        netBtn->setIcon(theme::makeIcon(
            theme::IconKind::Network,
            QColor(isInstalled ? QStringLiteral("#FFFFFF") : QStringLiteral("#475569"))));
        netBtn->setIconSize(QSize(16, 16));
        netBtn->setToolTip(isInstalled
            ? QStringLiteral("Lepas Printer Jaringan (Terpasang)")
            : QStringLiteral("Pasang sebagai Printer Jaringan (OS)"));

        auto* testBtn = new QPushButton(rowFrame);
        testBtn->setObjectName(QStringLiteral("IconBtn"));
        testBtn->setIcon(theme::makeIcon(theme::IconKind::TestPrint));
        testBtn->setIconSize(QSize(16, 16));
        testBtn->setToolTip(QStringLiteral("Uji Cetak (Test Print)"));

        connect(netBtn, &QPushButton::clicked, this, [this, p]() { emit addNetworkRequested(p); });
        connect(testBtn, &QPushButton::clicked, this, [this, p]() { emit testPrintRequested(p); });

        row->addWidget(netBtn);
        row->addWidget(testBtn);
        cardsLayout_->addWidget(rowFrame);
    }
    cardsLayout_->addStretch();
}

bool PrintersPage::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonRelease) {
        const auto* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::LeftButton) {
            const QString id = watched->property("printerId").toString();
            for (const auto& p : printers_) {
                if (p.id == id) {
                    emit printerSelected(p);
                    return true;
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace printedge::ui::pages
