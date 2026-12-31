#include "app/ui/pages/auth/page.hpp"
#include "app/ui/dialogs/seeder/dialog.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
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
    // Step 0: Halaman Connect (Pilih Server + Tombol Scan & Seeder)
    // =========================================================================
    auto* connectStep = new QWidget(stepStack_);
    auto* cRoot = new QVBoxLayout(connectStep);
    cRoot->setContentsMargins(0, 0, 0, 0);
    cRoot->setSpacing(0);

    auto* topWrap = new QWidget(connectStep);
    auto* topLay = new QVBoxLayout(topWrap);
    topLay->setContentsMargins(36, 28, 36, 16);
    topLay->setSpacing(16);

    auto* header = new QHBoxLayout();
    auto* brandCol = new QVBoxLayout();
    brandCol->setSpacing(2);
    auto* title = new QLabel(QStringLiteral("PrintEdge"), topWrap);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(QStringLiteral("Print Server"), topWrap);
    sub->setObjectName(QStringLiteral("BrandSub"));
    brandCol->addWidget(title);
    brandCol->addWidget(sub);

    auto* seederBtn = new QPushButton(topWrap);
    seederBtn->setObjectName(QStringLiteral("IconBtn"));
    seederBtn->setIcon(theme::makeIcon(theme::IconKind::Key));
    seederBtn->setIconSize(QSize(16, 16));
    seederBtn->setToolTip(QStringLiteral("Seeder Database"));
    connect(seederBtn, &QPushButton::clicked, this, [this]() {
        const QString target = manualEdit_->text().trimmed();
        if (target.isEmpty()) {
            setSeederFeedback(QStringLiteral("Pilih atau isi IP:50051 terlebih dahulu."), true);
            return;
        }
        dialogs::SeederDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            const QString host = target.section(':', 0, 0);
            bool okPort = false;
            quint16 port = target.section(':', 1, 1).toUShort(&okPort);
            if (!okPort) port = 50051;
            emit seederRequested(host, port, dlg.adminPin(), dlg.isDemoMode());
        }
    });

    auto* scanBtn = new QPushButton(topWrap);
    scanBtn->setObjectName(QStringLiteral("IconBtn"));
    scanBtn->setIcon(theme::makeIcon(theme::IconKind::Refresh));
    scanBtn->setIconSize(QSize(16, 16));
    scanBtn->setToolTip(QStringLiteral("Pindai Server"));
    connect(scanBtn, &QPushButton::clicked, this, &AuthPage::scanRequested);

    header->addLayout(brandCol);
    header->addStretch();
    header->addWidget(seederBtn);
    header->addWidget(scanBtn);
    topLay->addLayout(header);

    auto* scroll = new QScrollArea(topWrap);
    scroll->setWidgetResizable(true);
    auto* scrollContent = new QWidget(scroll);
    scrollContent->setObjectName(QStringLiteral("ScrollContent"));
    cardsLayout_ = new QVBoxLayout(scrollContent);
    cardsLayout_->setContentsMargins(0, 0, 0, 0);
    cardsLayout_->setSpacing(10);
    scroll->setWidget(scrollContent);
    topLay->addWidget(scroll, 1);

    cRoot->addWidget(topWrap, 1);

    // Edge-to-Edge Bottom Bar (Connect)
    auto* bottomBar = new QFrame(connectStep);
    bottomBar->setObjectName(QStringLiteral("BottomBar"));
    auto* barLay = new QVBoxLayout(bottomBar);
    barLay->setContentsMargins(36, 14, 36, 14);
    barLay->setSpacing(6);

    auto* barRow = new QHBoxLayout();
    barRow->setSpacing(10);
    manualEdit_ = new QLineEdit(bottomBar);
    manualEdit_->setPlaceholderText(QStringLiteral("IP:50051"));

    QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
    const QString saved = settings.value(QStringLiteral("lastTarget")).toString();
    if (!saved.isEmpty()) {
        manualEdit_->setText(saved);
        selectedEndpoint_ = saved;
    }

    auto* nextBtn = new QPushButton(bottomBar);
    nextBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
    nextBtn->setIcon(theme::makeIcon(theme::IconKind::Connect, QColor(QStringLiteral("#FFFFFF"))));
    nextBtn->setIconSize(QSize(16, 16));
    nextBtn->setToolTip(QStringLiteral("Lanjut ke PIN"));
    connect(nextBtn, &QPushButton::clicked, this, [this]() {
        const QString target = manualEdit_->text().trimmed();
        if (target.isEmpty()) {
            setSeederFeedback(QStringLiteral("Pilih server atau masukkan IP:50051."), true);
            return;
        }
        QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
        settings.setValue(QStringLiteral("lastTarget"), target);

        const QString host = target.section(':', 0, 0);
        bool okPort = false;
        quint16 port = target.section(':', 1, 1).toUShort(&okPort);
        if (!okPort) port = 50051;
        goToPinStep(host, port, target);
    });
    connect(manualEdit_, &QLineEdit::returnPressed, nextBtn, &QPushButton::click);

    barRow->addWidget(manualEdit_, 1);
    barRow->addWidget(nextBtn);
    barLay->addLayout(barRow);

    connectStatus_ = new QLabel(bottomBar);
    connectStatus_->setVisible(false);
    barLay->addWidget(connectStatus_);
    cRoot->addWidget(bottomBar);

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
    rebuildServerCards();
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
        manualEdit_->setText(endpoint);
    }
    rebuildServerCards();
}

void AuthPage::rebuildServerCards() {
    while (cardsLayout_->count() > 0) {
        QLayoutItem* item = cardsLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (servers_.isEmpty()) {
        auto* empty = new QLabel(QStringLiteral("Memindai..."), this);
        empty->setObjectName(QStringLiteral("CardMeta"));
        cardsLayout_->addWidget(empty);
        cardsLayout_->addStretch();
        return;
    }

    for (const auto& srv : servers_) {
        const QString endpoint = QStringLiteral("%1:%2").arg(srv.host).arg(srv.port);
        const bool isSelected = (endpoint == selectedEndpoint_);

        auto* card = new QFrame(this);
        card->setObjectName(QStringLiteral("Card"));
        if (isSelected) {
            card->setStyleSheet(QStringLiteral("QFrame#Card { border: 1px solid #2563EB; background-color: #FFFFFF; }"));
        }

        auto* row = new QHBoxLayout(card);
        row->setContentsMargins(16, 12, 16, 12);
        row->setSpacing(12);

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

        auto* pickBtn = new QPushButton(card);
        pickBtn->setObjectName(isSelected ? QStringLiteral("IconPrimaryBtn") : QStringLiteral("IconBtn"));
        pickBtn->setIcon(theme::makeIcon(theme::IconKind::Save,
                                         QColor(isSelected ? QStringLiteral("#FFFFFF") : QStringLiteral("#475569"))));
        pickBtn->setIconSize(QSize(16, 16));
        pickBtn->setToolTip(QStringLiteral("Pilih"));
        connect(pickBtn, &QPushButton::clicked, this, [this, srv, endpoint]() {
            selectedEndpoint_ = endpoint;
            manualEdit_->setText(endpoint);
            connectStatus_->setVisible(false);
            QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
            settings.setValue(QStringLiteral("lastTarget"), endpoint);
            goToPinStep(srv.host, srv.port, endpoint);
        });

        row->addLayout(col);
        row->addStretch();
        row->addWidget(countPill);
        row->addWidget(pickBtn);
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
