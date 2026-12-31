#include "app/ui/pages/printers/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>

namespace printedge::ui::pages {

PrintersPage::PrintersPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* pageHead = new QFrame(this);
    pageHead->setObjectName(QStringLiteral("PageHead"));
    pageHead->setStyleSheet(QStringLiteral("QFrame#PageHead { background: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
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
        emptyRow->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border-bottom: 1px solid #E2E8F0;"));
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
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#PrinterRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
            "QFrame#PrinterRow:hover { background-color: #F8FAFC; }"));

        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 16, 28, 16);
        row->setSpacing(14);

        auto* infoCol = new QVBoxLayout();
        infoCol->setSpacing(2);
        const QString displayName = p.alias.isEmpty() ? p.product : p.alias;
        auto* nameLbl = new QLabel(displayName, rowFrame);
        nameLbl->setObjectName(QStringLiteral("CardTitle"));

        const QString vidPid = QStringLiteral("%1:%2")
                                   .arg(p.vendorId, 4, 16, QChar('0'))
                                   .arg(p.productId, 4, 16, QChar('0'));
        auto* metaLbl = new QLabel(
            QStringLiteral("%1 · %2 · %3").arg(p.manufacturer, vidPid, p.busId), rowFrame);
        metaLbl->setObjectName(QStringLiteral("CardMeta"));
        infoCol->addWidget(nameLbl);
        infoCol->addWidget(metaLbl);

        const QString modeText = p.isVirtualUsb ? QStringLiteral("Virtual USB") : QStringLiteral("Network");
        const QString stateText = p.locked ? QStringLiteral("Locked: %1").arg(p.lockedBy) : QStringLiteral("Tersedia");
        auto* statusLbl = new QLabel(QStringLiteral("%1 · ● %2").arg(modeText, stateText), rowFrame);
        statusLbl->setStyleSheet(
            p.locked ? QStringLiteral("color: #B45309; font-size: 12px; font-weight: 600;")
                     : QStringLiteral("color: #059669; font-size: 12px; font-weight: 600;"));

        row->addLayout(infoCol);
        row->addStretch();
        row->addWidget(statusLbl);

        if (p.isVirtualUsb) {
            auto* attachBtn = new QPushButton(rowFrame);
            attachBtn->setFixedSize(34, 34);
            attachBtn->setStyleSheet(QStringLiteral(
                "QPushButton { background-color: #2563EB; border: none; border-radius: 8px; }"
                "QPushButton:hover { background-color: #1D4ED8; }"));
            attachBtn->setIcon(theme::makeIcon(theme::IconKind::Usb, QColor(QStringLiteral("#FFFFFF"))));
            attachBtn->setIconSize(QSize(16, 16));
            attachBtn->setToolTip(QStringLiteral("Attach Virtual USB"));

            auto* detachBtn = new QPushButton(rowFrame);
            detachBtn->setObjectName(QStringLiteral("IconBtn"));
            detachBtn->setIcon(theme::makeIcon(theme::IconKind::Detach));
            detachBtn->setIconSize(QSize(16, 16));
            detachBtn->setToolTip(QStringLiteral("Detach USB"));

            connect(attachBtn, &QPushButton::clicked, this, [this, p]() { emit attachUsbRequested(p); });
            connect(detachBtn, &QPushButton::clicked, this, [this, p]() { emit detachUsbRequested(p); });
            row->addWidget(attachBtn);
            row->addWidget(detachBtn);
        }

        auto* netBtn = new QPushButton(rowFrame);
        netBtn->setFixedSize(34, 34);
        if (p.isVirtualUsb) {
            netBtn->setObjectName(QStringLiteral("IconBtn"));
        } else {
            netBtn->setStyleSheet(QStringLiteral(
                "QPushButton { background-color: #2563EB; border: none; border-radius: 8px; }"
                "QPushButton:hover { background-color: #1D4ED8; }"));
        }
        netBtn->setIcon(theme::makeIcon(
            theme::IconKind::Network,
            QColor(p.isVirtualUsb ? QStringLiteral("#475569") : QStringLiteral("#FFFFFF"))));
        netBtn->setIconSize(QSize(16, 16));
        netBtn->setToolTip(QStringLiteral("Add Network Printer"));

        auto* testBtn = new QPushButton(rowFrame);
        testBtn->setObjectName(QStringLiteral("IconBtn"));
        testBtn->setIcon(theme::makeIcon(theme::IconKind::TestPrint));
        testBtn->setIconSize(QSize(16, 16));
        testBtn->setToolTip(QStringLiteral("Test Print"));

        connect(netBtn, &QPushButton::clicked, this, [this, p]() { emit addNetworkRequested(p); });
        connect(testBtn, &QPushButton::clicked, this, [this, p]() { emit testPrintRequested(p); });

        row->addWidget(netBtn);
        row->addWidget(testBtn);
        cardsLayout_->addWidget(rowFrame);
    }
    cardsLayout_->addStretch();
}

} // namespace printedge::ui::pages
