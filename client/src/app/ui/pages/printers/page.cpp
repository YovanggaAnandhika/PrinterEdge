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

    auto* topBar = new QFrame(this);
    topBar->setObjectName(QStringLiteral("TopBar"));
    auto* topLay = new QHBoxLayout(topBar);
    topLay->setContentsMargins(28, 16, 28, 16);
    auto* title = new QLabel(QStringLiteral("Printer"), topBar);
    title->setObjectName(QStringLiteral("PageTitle"));
    subLabel_ = new QLabel(QStringLiteral("Offline"), topBar);
    subLabel_->setObjectName(QStringLiteral("PillMuted"));
    topLay->addWidget(title);
    topLay->addStretch();
    topLay->addWidget(subLabel_);
    root->addWidget(topBar);

    auto* body = new QWidget(this);
    auto* bodyLay = new QVBoxLayout(body);
    bodyLay->setContentsMargins(28, 20, 28, 20);
    bodyLay->setSpacing(12);

    auto* scroll = new QScrollArea(body);
    scroll->setWidgetResizable(true);
    auto* scrollContent = new QWidget(scroll);
    scrollContent->setObjectName(QStringLiteral("ScrollContent"));
    cardsLayout_ = new QVBoxLayout(scrollContent);
    cardsLayout_->setContentsMargins(0, 0, 0, 0);
    cardsLayout_->setSpacing(12);
    scroll->setWidget(scrollContent);

    bodyLay->addWidget(scroll, 1);

    feedbackLabel_ = new QLabel(body);
    bodyLay->addWidget(feedbackLabel_);
    root->addWidget(body, 1);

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
    feedbackLabel_->setStyleSheet(isError ? QStringLiteral("color: #F87171; font-size: 12px;")
                                          : QStringLiteral("color: #34D399; font-size: 12px;"));
    feedbackLabel_->setText(message);
}

void PrintersPage::rebuildCards() {
    while (cardsLayout_->count() > 0) {
        QLayoutItem* item = cardsLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (printers_.isEmpty()) {
        auto* emptyCard = new QFrame(this);
        emptyCard->setObjectName(QStringLiteral("Card"));
        auto* lay = new QVBoxLayout(emptyCard);
        lay->setContentsMargins(20, 24, 20, 24);
        auto* msg = new QLabel(QStringLiteral("Tidak ada printer USB."), emptyCard);
        msg->setObjectName(QStringLiteral("CardMeta"));
        lay->addWidget(msg);
        cardsLayout_->addWidget(emptyCard);
        cardsLayout_->addStretch();
        return;
    }

    for (const auto& p : printers_) {
        auto* card = new QFrame(this);
        card->setObjectName(QStringLiteral("Card"));
        auto* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 16, 18, 16);
        cardLayout->setSpacing(12);

        // Top row: Name + Badges
        auto* topRow = new QHBoxLayout();
        auto* infoCol = new QVBoxLayout();
        infoCol->setSpacing(3);
        const QString displayName = p.alias.isEmpty() ? p.product : p.alias;
        auto* nameLbl = new QLabel(displayName, card);
        nameLbl->setObjectName(QStringLiteral("CardTitle"));

        const QString vidPid = QStringLiteral("%1:%2")
                                   .arg(p.vendorId, 4, 16, QChar('0'))
                                   .arg(p.productId, 4, 16, QChar('0'));
        auto* metaLbl = new QLabel(
            QStringLiteral("%1 · VID:PID %2 · Bus %3").arg(p.manufacturer, vidPid, p.busId), card);
        metaLbl->setObjectName(QStringLiteral("CardMeta"));
        infoCol->addWidget(nameLbl);
        infoCol->addWidget(metaLbl);

        auto* modePill = new QLabel(p.isVirtualUsb ? QStringLiteral("Virtual USB") : QStringLiteral("Network"), card);
        modePill->setObjectName(QStringLiteral("PillBlue"));

        auto* statusPill = new QLabel(
            p.locked ? QStringLiteral("Locked: %1").arg(p.lockedBy) : QStringLiteral("Tersedia"), card);
        statusPill->setObjectName(p.locked ? QStringLiteral("PillAmber") : QStringLiteral("PillGreen"));

        topRow->addLayout(infoCol);
        topRow->addStretch();
        topRow->addWidget(modePill);
        topRow->addWidget(statusPill);
        cardLayout->addLayout(topRow);

        // Action row (icon-only)
        auto* actionRow = new QHBoxLayout();
        actionRow->setSpacing(8);

        if (p.isVirtualUsb) {
            auto* attachBtn = new QPushButton(card);
            attachBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
            attachBtn->setIcon(theme::makeIcon(theme::IconKind::Usb, QColor(QStringLiteral("#FFFFFF"))));
            attachBtn->setIconSize(QSize(16, 16));
            attachBtn->setToolTip(QStringLiteral("Attach Virtual USB"));

            auto* detachBtn = new QPushButton(card);
            detachBtn->setObjectName(QStringLiteral("IconBtn"));
            detachBtn->setIcon(theme::makeIcon(theme::IconKind::Detach));
            detachBtn->setIconSize(QSize(16, 16));
            detachBtn->setToolTip(QStringLiteral("Detach USB"));

            connect(attachBtn, &QPushButton::clicked, this, [this, p]() { emit attachUsbRequested(p); });
            connect(detachBtn, &QPushButton::clicked, this, [this, p]() { emit detachUsbRequested(p); });
            actionRow->addWidget(attachBtn);
            actionRow->addWidget(detachBtn);
        }

        auto* netBtn = new QPushButton(card);
        netBtn->setObjectName(p.isVirtualUsb ? QStringLiteral("IconBtn") : QStringLiteral("IconPrimaryBtn"));
        netBtn->setIcon(theme::makeIcon(
            theme::IconKind::Network,
            QColor(p.isVirtualUsb ? QStringLiteral("#475569") : QStringLiteral("#FFFFFF"))));
        netBtn->setIconSize(QSize(16, 16));
        netBtn->setToolTip(QStringLiteral("Add Network Printer"));

        auto* testBtn = new QPushButton(card);
        testBtn->setObjectName(QStringLiteral("IconBtn"));
        testBtn->setIcon(theme::makeIcon(theme::IconKind::TestPrint));
        testBtn->setIconSize(QSize(16, 16));
        testBtn->setToolTip(QStringLiteral("Test Print"));

        connect(netBtn, &QPushButton::clicked, this, [this, p]() { emit addNetworkRequested(p); });
        connect(testBtn, &QPushButton::clicked, this, [this, p]() { emit testPrintRequested(p); });

        actionRow->addWidget(netBtn);
        actionRow->addWidget(testBtn);
        actionRow->addStretch();
        cardLayout->addLayout(actionRow);

        cardsLayout_->addWidget(card);
    }
    cardsLayout_->addStretch();
}

} // namespace printedge::ui::pages
