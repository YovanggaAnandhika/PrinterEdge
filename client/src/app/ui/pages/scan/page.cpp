#include "app/ui/pages/scan/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QHBoxLayout>
#include <QScrollArea>
#include <QSettings>

namespace printedge::ui::pages {

ScanPage::ScanPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* topWrap = new QWidget(this);
    auto* topLay = new QVBoxLayout(topWrap);
    topLay->setContentsMargins(28, 24, 28, 16);
    topLay->setSpacing(16);

    // Header
    auto* header = new QHBoxLayout();
    auto* title = new QLabel(QStringLiteral("Pindai"), topWrap);
    title->setObjectName(QStringLiteral("PageTitle"));

    auto* scanBtn = new QPushButton(topWrap);
    scanBtn->setObjectName(QStringLiteral("IconBtn"));
    scanBtn->setIcon(theme::makeIcon(theme::IconKind::Refresh));
    scanBtn->setIconSize(QSize(16, 16));
    scanBtn->setToolTip(QStringLiteral("Pindai Ulang"));
    connect(scanBtn, &QPushButton::clicked, this, &ScanPage::scanRequested);

    header->addWidget(title);
    header->addStretch();
    header->addWidget(scanBtn);
    topLay->addLayout(header);

    // Discovered server cards
    auto* scroll = new QScrollArea(topWrap);
    scroll->setWidgetResizable(true);
    auto* scrollContent = new QWidget(scroll);
    scrollContent->setObjectName(QStringLiteral("ScrollContent"));
    cardsLayout_ = new QVBoxLayout(scrollContent);
    cardsLayout_->setContentsMargins(0, 0, 0, 0);
    cardsLayout_->setSpacing(10);

    emptyLabel_ = new QLabel(QStringLiteral("Memindai..."), scrollContent);
    emptyLabel_->setObjectName(QStringLiteral("CardMeta"));
    cardsLayout_->addWidget(emptyLabel_);
    cardsLayout_->addStretch();

    scroll->setWidget(scrollContent);
    topLay->addWidget(scroll, 1);
    root->addWidget(topWrap, 1);

    // Edge-to-Edge Bottom Bar
    auto* authBar = new QFrame(this);
    authBar->setObjectName(QStringLiteral("BottomBar"));
    auto* authLayout = new QVBoxLayout(authBar);
    authLayout->setContentsMargins(28, 14, 28, 14);
    authLayout->setSpacing(6);

    auto* row = new QHBoxLayout();
    row->setSpacing(10);
    manualEdit_ = new QLineEdit(authBar);
    manualEdit_->setPlaceholderText(QStringLiteral("IP:50051"));
    passwordEdit_ = new QLineEdit(authBar);
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setPlaceholderText(QStringLiteral("Password"));

    QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
    const QString savedTarget = settings.value(QStringLiteral("lastTarget")).toString();
    if (!savedTarget.isEmpty()) {
        manualEdit_->setText(savedTarget);
        selectedEndpoint_ = savedTarget;
    }

    auto* connectBtn = new QPushButton(authBar);
    connectBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
    connectBtn->setIcon(theme::makeIcon(theme::IconKind::Connect, QColor(QStringLiteral("#FFFFFF"))));
    connectBtn->setIconSize(QSize(16, 16));
    connectBtn->setToolTip(QStringLiteral("Connect"));
    connect(connectBtn, &QPushButton::clicked, this, [this]() {
        const QString target = manualEdit_->text().trimmed();
        if (target.isEmpty()) {
            setError(QStringLiteral("Pilih server atau masukkan IP:50051."));
            return;
        }
        QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
        settings.setValue(QStringLiteral("lastTarget"), target);
        const QString host = target.section(':', 0, 0);
        bool okPort = false;
        quint16 port = target.section(':', 1, 1).toUShort(&okPort);
        if (!okPort) port = 50051;
        feedbackLabel_->clear();
        emit connectRequested(host, port, passwordEdit_->text());
    });
    connect(passwordEdit_, &QLineEdit::returnPressed, connectBtn, &QPushButton::click);

    row->addWidget(manualEdit_, 2);
    row->addWidget(passwordEdit_, 2);
    row->addWidget(connectBtn);
    authLayout->addLayout(row);

    feedbackLabel_ = new QLabel(authBar);
    feedbackLabel_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px;"));
    feedbackLabel_->setVisible(false);
    authLayout->addWidget(feedbackLabel_);

    root->addWidget(authBar);
}

void ScanPage::upsertServer(const printedge::core::scan::DiscoveredServer& srv) {
    const QString endpoint = QStringLiteral("%1:%2").arg(srv.host).arg(srv.port);
    for (auto& existing : servers_) {
        const QString ep = QStringLiteral("%1:%2").arg(existing.host).arg(existing.port);
        if (ep == endpoint) {
            existing = srv;
            rebuildCards();
            return;
        }
    }
    servers_.append(srv);
    if (selectedEndpoint_.isEmpty()) {
        selectEndpoint(endpoint);
    }
    rebuildCards();
}

void ScanPage::setError(const QString& message) {
    feedbackLabel_->setText(message);
    feedbackLabel_->setVisible(!message.isEmpty());
}

void ScanPage::selectEndpoint(const QString& endpoint) {
    selectedEndpoint_ = endpoint;
    manualEdit_->setText(endpoint);
}

void ScanPage::rebuildCards() {
    while (cardsLayout_->count() > 0) {
        QLayoutItem* item = cardsLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (servers_.isEmpty()) {
        emptyLabel_ = new QLabel(QStringLiteral("Tidak ada server ditemukan."), this);
        emptyLabel_->setObjectName(QStringLiteral("CardMeta"));
        cardsLayout_->addWidget(emptyLabel_);
        cardsLayout_->addStretch();
        return;
    }

    for (const auto& srv : servers_) {
        const QString endpoint = QStringLiteral("%1:%2").arg(srv.host).arg(srv.port);
        const bool isSelected = (endpoint == selectedEndpoint_);

        auto* card = new QFrame(this);
        card->setObjectName(QStringLiteral("Card"));
        if (isSelected) {
            card->setStyleSheet(QStringLiteral("QFrame#Card { border: 1px solid #3B82F6; background-color: #1E293B; }"));
        }

        auto* layout = new QHBoxLayout(card);
        layout->setContentsMargins(16, 14, 16, 14);
        layout->setSpacing(12);

        auto* infoCol = new QVBoxLayout();
        infoCol->setSpacing(4);
        auto* nameLbl = new QLabel(srv.name, card);
        nameLbl->setObjectName(QStringLiteral("CardTitle"));
        auto* hostLbl = new QLabel(endpoint, card);
        hostLbl->setObjectName(QStringLiteral("CardMeta"));
        infoCol->addWidget(nameLbl);
        infoCol->addWidget(hostLbl);

        auto* countPill = new QLabel(QStringLiteral("%1 Printer").arg(srv.printerCount), card);
        countPill->setObjectName(srv.printerCount > 0 ? QStringLiteral("PillGreen") : QStringLiteral("PillMuted"));

        auto* selectBtn = new QPushButton(card);
        selectBtn->setObjectName(isSelected ? QStringLiteral("IconPrimaryBtn") : QStringLiteral("IconBtn"));
        selectBtn->setIcon(theme::makeIcon(theme::IconKind::Save,
                                           QColor(isSelected ? QStringLiteral("#FFFFFF") : QStringLiteral("#475569"))));
        selectBtn->setIconSize(QSize(16, 16));
        selectBtn->setToolTip(isSelected ? QStringLiteral("Terpilih") : QStringLiteral("Pilih"));
        connect(selectBtn, &QPushButton::clicked, this, [this, endpoint]() {
            selectEndpoint(endpoint);
            rebuildCards();
        });

        layout->addLayout(infoCol);
        layout->addStretch();
        layout->addWidget(countPill);
        layout->addWidget(selectBtn);

        cardsLayout_->addWidget(card);
    }
    cardsLayout_->addStretch();
}

} // namespace printedge::ui::pages
