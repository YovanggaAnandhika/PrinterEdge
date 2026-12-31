#include "app/ui/pages/auth/page.hpp"
#include "app/ui/dialogs/seeder/dialog.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QScrollArea>
#include <QSettings>

namespace printedge::ui::pages {

AuthPage::AuthPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    stepStack_ = new QStackedWidget(this);

    // =========================================================================
    // Step 0: Top Header Bar + Modern Server List + Manual Add Button
    // =========================================================================
    auto* connectStep = new QWidget(stepStack_);
    auto* cRoot = new QVBoxLayout(connectStep);
    cRoot->setContentsMargins(0, 0, 0, 0);
    cRoot->setSpacing(0);

    // Top Header UI (edge-to-edge)
    auto* topBar = new QFrame(connectStep);
    topBar->setObjectName(QStringLiteral("TopBar"));
    auto* header = new QHBoxLayout(topBar);
    header->setContentsMargins(28, 16, 28, 16);
    header->setSpacing(10);

    auto* brandCol = new QVBoxLayout();
    brandCol->setSpacing(2);
    auto* title = new QLabel(QStringLiteral("PrintEdge"), topBar);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(QStringLiteral("Print Server"), topBar);
    sub->setObjectName(QStringLiteral("BrandSub"));
    brandCol->addWidget(title);
    brandCol->addWidget(sub);

    auto* addManualBtn = new QPushButton(topBar);
    addManualBtn->setObjectName(QStringLiteral("IconBtn"));
    addManualBtn->setIcon(theme::makeIcon(theme::IconKind::Plus));
    addManualBtn->setIconSize(QSize(16, 16));
    addManualBtn->setToolTip(QStringLiteral("Tambah Server Manual"));
    connect(addManualBtn, &QPushButton::clicked, this, &AuthPage::openManualAdd);

    auto* seederBtn = new QPushButton(topBar);
    seederBtn->setObjectName(QStringLiteral("IconBtn"));
    seederBtn->setIcon(theme::makeIcon(theme::IconKind::Key));
    seederBtn->setIconSize(QSize(16, 16));
    seederBtn->setToolTip(QStringLiteral("Seeder Database"));
    connect(seederBtn, &QPushButton::clicked, this, [this]() {
        if (selectedEndpoint_.isEmpty()) {
            setSeederFeedback(QStringLiteral("Pilih atau tambah server terlebih dahulu."), true);
            return;
        }
        dialogs::SeederDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            const QString host = selectedEndpoint_.section(':', 0, 0);
            bool okPort = false;
            quint16 port = selectedEndpoint_.section(':', 1, 1).toUShort(&okPort);
            if (!okPort) port = 50051;
            emit seederRequested(host, port, dlg.adminPin(), dlg.isDemoMode());
        }
    });

    auto* scanBtn = new QPushButton(topBar);
    scanBtn->setObjectName(QStringLiteral("IconBtn"));
    scanBtn->setIcon(theme::makeIcon(theme::IconKind::Refresh));
    scanBtn->setIconSize(QSize(16, 16));
    scanBtn->setToolTip(QStringLiteral("Pindai Ulang"));
    connect(scanBtn, &QPushButton::clicked, this, &AuthPage::scanRequested);

    header->addLayout(brandCol);
    header->addStretch();
    header->addWidget(addManualBtn);
    header->addWidget(seederBtn);
    header->addWidget(scanBtn);
    cRoot->addWidget(topBar);

    // Center Modern List
    auto* centerWrap = new QWidget(connectStep);
    auto* centerLay = new QHBoxLayout(centerWrap);
    centerLay->setContentsMargins(28, 24, 28, 24);

    auto* listContainer = new QWidget(centerWrap);
    listContainer->setMaximumWidth(640);
    auto* listLay = new QVBoxLayout(listContainer);
    listLay->setContentsMargins(0, 0, 0, 0);
    listLay->setSpacing(12);

    auto* listHead = new QHBoxLayout();
    auto* listTitle = new QLabel(QStringLiteral("Server Tersedia"), listContainer);
    listTitle->setObjectName(QStringLiteral("CardTitle"));
    countPill_ = new QLabel(QStringLiteral("0 Server"), listContainer);
    countPill_->setObjectName(QStringLiteral("PillMuted"));
    listHead->addWidget(listTitle);
    listHead->addStretch();
    listHead->addWidget(countPill_);
    listLay->addLayout(listHead);

    auto* scroll = new QScrollArea(listContainer);
    scroll->setWidgetResizable(true);
    auto* scrollContent = new QWidget(scroll);
    scrollContent->setObjectName(QStringLiteral("ScrollContent"));
    cardsLayout_ = new QVBoxLayout(scrollContent);
    cardsLayout_->setContentsMargins(0, 0, 0, 0);
    cardsLayout_->setSpacing(10);
    scroll->setWidget(scrollContent);
    listLay->addWidget(scroll, 1);

    connectStatus_ = new QLabel(listContainer);
    connectStatus_->setVisible(false);
    listLay->addWidget(connectStatus_);

    centerLay->addStretch();
    centerLay->addWidget(listContainer, 1);
    centerLay->addStretch();
    cRoot->addWidget(centerWrap, 1);

    stepStack_->addWidget(connectStep);

    // =========================================================================
    // Step 1: Halaman PIN (6-Digit PIN Boxes)
    // =========================================================================
    auto* pinStep = new QWidget(stepStack_);
    auto* pRoot = new QVBoxLayout(pinStep);
    pRoot->setContentsMargins(36, 28, 36, 28);

    auto* backRow = new QHBoxLayout();
    auto* backBtn = new QPushButton(pinStep);
    backBtn->setObjectName(QStringLiteral("IconBtn"));
    backBtn->setIcon(theme::makeIcon(theme::IconKind::Detach));
    backBtn->setIconSize(QSize(15, 15));
    backBtn->setToolTip(QStringLiteral("Kembali"));
    connect(backBtn, &QPushButton::clicked, this, &AuthPage::resetToConnect);
    backRow->addWidget(backBtn);
    backRow->addStretch();
    pRoot->addLayout(backRow);

    pRoot->addStretch();

    auto* pinCard = new QFrame(pinStep);
    pinCard->setObjectName(QStringLiteral("Card"));
    pinCard->setFixedWidth(380);
    auto* pcLay = new QVBoxLayout(pinCard);
    pcLay->setContentsMargins(28, 28, 28, 28);
    pcLay->setSpacing(16);

    auto* pinTitle = new QLabel(QStringLiteral("Masukkan PIN"), pinCard);
    pinTitle->setObjectName(QStringLiteral("PageTitle"));
    pinTitle->setAlignment(Qt::AlignCenter);
    pinTargetLabel_ = new QLabel(pinCard);
    pinTargetLabel_->setObjectName(QStringLiteral("CardMeta"));
    pinTargetLabel_->setAlignment(Qt::AlignCenter);
    pcLay->addWidget(pinTitle);
    pcLay->addWidget(pinTargetLabel_);

    auto* boxesRow = new QHBoxLayout();
    boxesRow->setSpacing(10);
    boxesRow->setAlignment(Qt::AlignCenter);
    auto* digitVal = new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]")), this);

    for (int i = 0; i < 6; ++i) {
        auto* box = new QLineEdit(pinCard);
        box->setFixedSize(44, 50);
        box->setAlignment(Qt::AlignCenter);
        box->setMaxLength(1);
        box->setEchoMode(QLineEdit::Password);
        box->setValidator(digitVal);
        box->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 700;"));
        box->installEventFilter(this);

        connect(box, &QLineEdit::textEdited, this, [this, i](const QString& txt) {
            if (!txt.isEmpty()) {
                if (i + 1 < pinBoxes_.size()) {
                    pinBoxes_[i + 1]->setFocus();
                } else {
                    submitPin();
                }
            }
        });

        pinBoxes_.append(box);
        boxesRow->addWidget(box);
    }
    pcLay->addLayout(boxesRow);

    pinErrorLabel_ = new QLabel(pinCard);
    pinErrorLabel_->setAlignment(Qt::AlignCenter);
    pinErrorLabel_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px;"));
    pinErrorLabel_->setVisible(false);
    pcLay->addWidget(pinErrorLabel_);

    auto* submitRow = new QHBoxLayout();
    submitRow->setAlignment(Qt::AlignCenter);
    auto* loginBtn = new QPushButton(pinCard);
    loginBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
    loginBtn->setIcon(theme::makeIcon(theme::IconKind::Connect, QColor(QStringLiteral("#FFFFFF"))));
    loginBtn->setIconSize(QSize(16, 16));
    loginBtn->setToolTip(QStringLiteral("Masuk"));
    connect(loginBtn, &QPushButton::clicked, this, &AuthPage::submitPin);
    submitRow->addWidget(loginBtn);
    pcLay->addLayout(submitRow);

    auto* centerRow = new QHBoxLayout();
    centerRow->addStretch();
    centerRow->addWidget(pinCard);
    centerRow->addStretch();
    pRoot->addLayout(centerRow);

    pRoot->addStretch();
    stepStack_->addWidget(pinStep);

    root->addWidget(stepStack_);

    QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
    selectedEndpoint_ = settings.value(QStringLiteral("lastTarget")).toString();
    rebuildServerCards();
}

void AuthPage::openManualAdd() {
    bool ok = false;
    const QString fallback = selectedEndpoint_.isEmpty() ? QStringLiteral("127.0.0.1:50051") : selectedEndpoint_;
    const QString input = QInputDialog::getText(
        this, QStringLiteral("Tambah Server"), QStringLiteral("Alamat IP:Port"),
        QLineEdit::Normal, fallback, &ok).trimmed();

    if (!ok || input.isEmpty()) return;

    const QString host = input.section(':', 0, 0);
    bool okPort = false;
    quint16 port = input.section(':', 1, 1).toUShort(&okPort);
    if (!okPort) port = 50051;

    printedge::core::scan::DiscoveredServer manualSrv;
    manualSrv.name = host;
    manualSrv.host = host;
    manualSrv.port = port;
    manualSrv.printerCount = 0;

    selectedEndpoint_ = QStringLiteral("%1:%2").arg(host).arg(port);
    QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
    settings.setValue(QStringLiteral("lastTarget"), selectedEndpoint_);
    upsertServer(manualSrv);
}

void AuthPage::upsertServer(const printedge::core::scan::DiscoveredServer& srv) {
    const QString endpoint = QStringLiteral("%1:%2").arg(srv.host).arg(srv.port);
    for (auto& existing : servers_) {
        if (QStringLiteral("%1:%2").arg(existing.host).arg(existing.port) == endpoint) {
            existing = srv;
            rebuildServerCards();
            return;
        }
    }
    servers_.append(srv);
    if (selectedEndpoint_.isEmpty()) {
        selectedEndpoint_ = endpoint;
    }
    rebuildServerCards();
}

void AuthPage::rebuildServerCards() {
    countPill_->setText(QStringLiteral("%1 Server").arg(servers_.size()));
    while (cardsLayout_->count() > 0) {
        QLayoutItem* item = cardsLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (servers_.isEmpty()) {
        auto* emptyCard = new QFrame(this);
        emptyCard->setObjectName(QStringLiteral("Card"));
        auto* lay = new QHBoxLayout(emptyCard);
        lay->setContentsMargins(20, 20, 20, 20);
        auto* empty = new QLabel(QStringLiteral("Memindai jaringan..."), emptyCard);
        empty->setObjectName(QStringLiteral("CardMeta"));
        auto* addBtn = new QPushButton(emptyCard);
        addBtn->setObjectName(QStringLiteral("IconBtn"));
        addBtn->setIcon(theme::makeIcon(theme::IconKind::Plus));
        addBtn->setIconSize(QSize(16, 16));
        addBtn->setToolTip(QStringLiteral("Tambah Manual"));
        connect(addBtn, &QPushButton::clicked, this, &AuthPage::openManualAdd);
        lay->addWidget(empty, 1);
        lay->addWidget(addBtn);
        cardsLayout_->addWidget(emptyCard);
        cardsLayout_->addStretch();
        return;
    }

    for (const auto& srv : servers_) {
        const QString endpoint = QStringLiteral("%1:%2").arg(srv.host).arg(srv.port);

        auto* card = new QFrame(this);
        card->setObjectName(QStringLiteral("Card"));

        auto* row = new QHBoxLayout(card);
        row->setContentsMargins(18, 14, 18, 14);
        row->setSpacing(14);

        auto* iconLbl = new QLabel(card);
        iconLbl->setPixmap(theme::makeIcon(theme::IconKind::Scan, QColor(QStringLiteral("#2563EB"))).pixmap(22, 22));

        auto* col = new QVBoxLayout();
        col->setSpacing(2);
        auto* name = new QLabel(srv.name, card);
        name->setObjectName(QStringLiteral("CardTitle"));
        auto* host = new QLabel(endpoint, card);
        host->setObjectName(QStringLiteral("CardMeta"));
        col->addWidget(name);
        col->addWidget(host);

        auto* countPill = new QLabel(QStringLiteral("%1 Printer").arg(srv.printerCount), card);
        countPill->setObjectName(srv.printerCount > 0 ? QStringLiteral("PillGreen") : QStringLiteral("PillMuted"));

        auto* connectBtn = new QPushButton(card);
        connectBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
        connectBtn->setIcon(theme::makeIcon(theme::IconKind::Connect, QColor(QStringLiteral("#FFFFFF"))));
        connectBtn->setIconSize(QSize(16, 16));
        connectBtn->setToolTip(QStringLiteral("Connect"));
        connect(connectBtn, &QPushButton::clicked, this, [this, srv, endpoint]() {
            selectedEndpoint_ = endpoint;
            connectStatus_->setVisible(false);
            QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
            settings.setValue(QStringLiteral("lastTarget"), endpoint);
            goToPinStep(srv.host, srv.port, endpoint);
        });

        row->addWidget(iconLbl);
        row->addLayout(col);
        row->addStretch();
        row->addWidget(countPill);
        row->addWidget(connectBtn);
        cardsLayout_->addWidget(card);
    }
    cardsLayout_->addStretch();
}

void AuthPage::goToPinStep(const QString& host, quint16 port, const QString& label) {
    targetHost_ = host;
    targetPort_ = port;
    pinTargetLabel_->setText(label);
    pinErrorLabel_->setVisible(false);
    clearPinBoxes();
    stepStack_->setCurrentIndex(1);
    if (!pinBoxes_.isEmpty()) pinBoxes_[0]->setFocus();
}

void AuthPage::resetToConnect() {
    clearPinBoxes();
    pinErrorLabel_->setVisible(false);
    stepStack_->setCurrentIndex(0);
}

void AuthPage::submitPin() {
    QString pin;
    for (auto* box : pinBoxes_) pin.append(box->text());
    if (pin.size() < 6) {
        setPinError(QStringLiteral("Masukkan 6 digit PIN."));
        return;
    }
    emit loginRequested(targetHost_, targetPort_, pin);
}

void AuthPage::clearPinBoxes() {
    for (auto* box : pinBoxes_) box->clear();
}

void AuthPage::setPinError(const QString& message) {
    pinErrorLabel_->setText(message);
    pinErrorLabel_->setVisible(!message.isEmpty());
    clearPinBoxes();
    if (!pinBoxes_.isEmpty()) pinBoxes_[0]->setFocus();
}

void AuthPage::setSeederFeedback(const QString& message, bool isError) {
    connectStatus_->setStyleSheet(isError ? QStringLiteral("color: #DC2626; font-size: 12px;")
                                          : QStringLiteral("color: #047857; font-size: 12px;"));
    connectStatus_->setText(message);
    connectStatus_->setVisible(!message.isEmpty());
}

bool AuthPage::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::KeyPress) {
        auto* ke = static_cast<QKeyEvent*>(event);
        for (int i = 0; i < pinBoxes_.size(); ++i) {
            if (watched == pinBoxes_[i]) {
                if (ke->key() == Qt::Key_Backspace && pinBoxes_[i]->text().isEmpty() && i > 0) {
                    pinBoxes_[i - 1]->setFocus();
                    pinBoxes_[i - 1]->clear();
                    return true;
                }
                if (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) {
                    submitPin();
                    return true;
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace printedge::ui::pages
