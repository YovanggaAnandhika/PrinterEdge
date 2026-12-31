#include "app/ui/pages/auth/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QHostInfo>
#include <QKeyEvent>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QScrollArea>
#include <QSettings>
#include <QShortcut>

namespace printedge::ui::pages {

AuthPage::AuthPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    stepStack_ = new QStackedWidget(this);

    // =========================================================================
    // Step 0: Top Header Bar + Full-Width Server List
    // =========================================================================
    auto* connectStep = new QWidget(stepStack_);
    auto* cRoot = new QVBoxLayout(connectStep);
    cRoot->setContentsMargins(0, 0, 0, 0);
    cRoot->setSpacing(0);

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
        seederPinEdit_->clear();
        seederDemoCheck_->setChecked(false);
        stepStack_->setCurrentIndex(4);
        seederPinEdit_->setFocus();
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

    auto* listContainer = new QWidget(connectStep);
    listContainer->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* listLay = new QVBoxLayout(listContainer);
    listLay->setContentsMargins(0, 0, 0, 0);
    listLay->setSpacing(0);

    auto* listHeadWrap = new QFrame(listContainer);
    listHeadWrap->setStyleSheet(QStringLiteral("background-color: #F8FAFC; border-bottom: 1px solid #E2E8F0;"));
    auto* listHead = new QHBoxLayout(listHeadWrap);
    listHead->setContentsMargins(28, 10, 28, 10);
    auto* listTitle = new QLabel(QStringLiteral("Server Tersedia"), listHeadWrap);
    listTitle->setObjectName(QStringLiteral("CardMeta"));
    countPill_ = new QLabel(QStringLiteral("0 Server"), listHeadWrap);
    countPill_->setObjectName(QStringLiteral("CardMeta"));
    listHead->addWidget(listTitle);
    listHead->addStretch();
    listHead->addWidget(countPill_);
    listLay->addWidget(listHeadWrap);

    auto* scroll = new QScrollArea(listContainer);
    scroll->setWidgetResizable(true);
    auto* scrollContent = new QWidget(scroll);
    scrollContent->setObjectName(QStringLiteral("ScrollContent"));
    cardsLayout_ = new QVBoxLayout(scrollContent);
    cardsLayout_->setContentsMargins(0, 0, 0, 0);
    cardsLayout_->setSpacing(0);
    scroll->setWidget(scrollContent);
    listLay->addWidget(scroll, 1);

    connectStatus_ = new QLabel(listContainer);
    connectStatus_->setContentsMargins(28, 8, 28, 8);
    connectStatus_->setVisible(false);
    listLay->addWidget(connectStatus_);
    cRoot->addWidget(listContainer, 1);
    stepStack_->addWidget(connectStep);

    // =========================================================================
    // Step 1: Halaman Username (Tanpa Card, iOS-Style)
    // =========================================================================
    auto* userStep = new QWidget(stepStack_);
    userStep->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* uRoot = new QVBoxLayout(userStep);
    uRoot->setContentsMargins(28, 22, 28, 28);

    auto* uTop = new QHBoxLayout();
    auto* uBackBtn = new QPushButton(userStep);
    uBackBtn->setFixedSize(38, 38);
    uBackBtn->setCursor(Qt::PointingHandCursor);
    uBackBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #F1F5F9; border: 1px solid #E2E8F0; border-radius: 19px; }"
        "QPushButton:hover { background-color: #E2E8F0; }"));
    uBackBtn->setIcon(theme::makeIcon(theme::IconKind::Back));
    uBackBtn->setIconSize(QSize(16, 16));
    uBackBtn->setToolTip(QStringLiteral("Kembali"));
    connect(uBackBtn, &QPushButton::clicked, this, &AuthPage::resetToConnect);

    uTop->addWidget(uBackBtn);
    uTop->addStretch();
    uRoot->addLayout(uTop);

    uRoot->addStretch();

    auto* uCenter = new QVBoxLayout();
    uCenter->setAlignment(Qt::AlignHCenter);
    uCenter->setSpacing(14);

    auto* uAvatar = new QLabel(userStep);
    uAvatar->setFixedSize(64, 64);
    uAvatar->setAlignment(Qt::AlignCenter);
    uAvatar->setStyleSheet(QStringLiteral("background-color: #EFF6FF; border-radius: 32px;"));
    uAvatar->setPixmap(theme::makeIcon(theme::IconKind::Printer, QColor(QStringLiteral("#2563EB"))).pixmap(28, 28));

    auto* uTitle = new QLabel(QStringLiteral("Masuk"), userStep);
    uTitle->setAlignment(Qt::AlignCenter);
    uTitle->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700; color: #0F172A;"));

    auto* uSub = new QLabel(QStringLiteral("Masukkan username akun"), userStep);
    uSub->setAlignment(Qt::AlignCenter);
    uSub->setStyleSheet(QStringLiteral("font-size: 13px; color: #64748B;"));

    usernameEdit_ = new QLineEdit(userStep);
    usernameEdit_->setFixedSize(300, 46);
    usernameEdit_->setAlignment(Qt::AlignCenter);
    usernameEdit_->setPlaceholderText(QStringLiteral("Username"));
    usernameEdit_->setStyleSheet(QStringLiteral(
        "QLineEdit { background-color: #F1F5F9; border: 1.5px solid #E2E8F0; border-radius: 14px; "
        "font-size: 15px; font-weight: 500; color: #0F172A; padding: 0 16px; }"
        "QLineEdit:focus { background-color: #FFFFFF; border: 1.5px solid #2563EB; }"));

    userErrorLabel_ = new QLabel(userStep);
    userErrorLabel_->setAlignment(Qt::AlignCenter);
    userErrorLabel_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px;"));
    userErrorLabel_->setVisible(false);

    auto* uNextBtn = new QPushButton(userStep);
    uNextBtn->setFixedSize(46, 46);
    uNextBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #2563EB; border: none; border-radius: 23px; }"
        "QPushButton:hover { background-color: #1D4ED8; }"));
    uNextBtn->setIcon(theme::makeIcon(theme::IconKind::Connect, QColor(QStringLiteral("#FFFFFF"))));
    uNextBtn->setIconSize(QSize(18, 18));
    uNextBtn->setToolTip(QStringLiteral("Lanjut ke PIN"));
    connect(uNextBtn, &QPushButton::clicked, this, &AuthPage::goToPinStep);
    connect(usernameEdit_, &QLineEdit::returnPressed, this, &AuthPage::goToPinStep);

    auto* uFieldRow = new QHBoxLayout();
    uFieldRow->setAlignment(Qt::AlignCenter);
    uFieldRow->setSpacing(10);
    uFieldRow->addWidget(usernameEdit_);
    uFieldRow->addWidget(uNextBtn);

    uCenter->addWidget(uAvatar, 0, Qt::AlignCenter);
    uCenter->addWidget(uTitle);
    uCenter->addWidget(uSub);
    uCenter->addSpacing(6);
    uCenter->addLayout(uFieldRow);
    uCenter->addWidget(userErrorLabel_);
    uRoot->addLayout(uCenter);

    uRoot->addStretch();
    stepStack_->addWidget(userStep);

    // =========================================================================
    // Step 2: Halaman PIN (Tanpa Card, iOS-Style)
    // =========================================================================
    auto* pinStep = new QWidget(stepStack_);
    pinStep->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* pRoot = new QVBoxLayout(pinStep);
    pRoot->setContentsMargins(28, 22, 28, 28);

    auto* pTop = new QHBoxLayout();
    auto* pBackBtn = new QPushButton(pinStep);
    pBackBtn->setFixedSize(38, 38);
    pBackBtn->setCursor(Qt::PointingHandCursor);
    pBackBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #F1F5F9; border: 1px solid #E2E8F0; border-radius: 19px; }"
        "QPushButton:hover { background-color: #E2E8F0; }"));
    pBackBtn->setIcon(theme::makeIcon(theme::IconKind::Back));
    pBackBtn->setIconSize(QSize(16, 16));
    pBackBtn->setToolTip(QStringLiteral("Kembali ke Username"));
    connect(pBackBtn, &QPushButton::clicked, this, [this]() {
        clearPinBoxes();
        pinErrorLabel_->setVisible(false);
        stepStack_->setCurrentIndex(1);
        usernameEdit_->setFocus();
    });
    pTop->addWidget(pBackBtn);
    pTop->addStretch();
    pRoot->addLayout(pTop);

    pRoot->addStretch();

    auto* pCenter = new QVBoxLayout();
    pCenter->setAlignment(Qt::AlignHCenter);
    pCenter->setSpacing(14);

    pinAvatar_ = new QLabel(QStringLiteral("U"), pinStep);
    pinAvatar_->setFixedSize(64, 64);
    pinAvatar_->setAlignment(Qt::AlignCenter);
    pinAvatar_->setStyleSheet(QStringLiteral(
        "background-color: #EFF6FF; color: #1D4ED8; border-radius: 32px; font-size: 24px; font-weight: 700;"));

    auto* pinTitle = new QLabel(QStringLiteral("Masukkan PIN"), pinStep);
    pinTitle->setAlignment(Qt::AlignCenter);
    pinTitle->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700; color: #0F172A;"));

    pinUserLabel_ = new QLabel(pinStep);
    pinUserLabel_->setAlignment(Qt::AlignCenter);
    pinUserLabel_->setStyleSheet(QStringLiteral("font-size: 13px; color: #64748B;"));

    auto* boxesRow = new QHBoxLayout();
    boxesRow->setSpacing(12);
    boxesRow->setAlignment(Qt::AlignCenter);
    auto* digitVal = new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]")), this);

    for (int i = 0; i < 6; ++i) {
        auto* box = new QLineEdit(pinStep);
        box->setFixedSize(46, 54);
        box->setAlignment(Qt::AlignCenter);
        box->setMaxLength(1);
        box->setEchoMode(QLineEdit::Password);
        box->setValidator(digitVal);
        box->setStyleSheet(QStringLiteral(
            "QLineEdit { background-color: #F1F5F9; border: 1.5px solid #E2E8F0; border-radius: 14px; "
            "font-size: 20px; font-weight: 700; color: #0F172A; }"
            "QLineEdit:focus { background-color: #FFFFFF; border: 1.5px solid #2563EB; }"));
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

    pinErrorLabel_ = new QLabel(pinStep);
    pinErrorLabel_->setAlignment(Qt::AlignCenter);
    pinErrorLabel_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px;"));
    pinErrorLabel_->setVisible(false);

    pCenter->addWidget(pinAvatar_, 0, Qt::AlignCenter);
    pCenter->addWidget(pinTitle);
    pCenter->addWidget(pinUserLabel_);
    pCenter->addSpacing(8);
    pCenter->addLayout(boxesRow);
    pCenter->addWidget(pinErrorLabel_);
    pRoot->addLayout(pCenter);

    pRoot->addStretch();
    stepStack_->addWidget(pinStep);

    // =========================================================================
    // STEP 3: Tambah Server Manual (Halaman Sendiri)
    // =========================================================================
    auto* manualStep = new QWidget(stepStack_);
    manualStep->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* mRoot = new QVBoxLayout(manualStep);
    mRoot->setContentsMargins(0, 0, 0, 0);
    mRoot->setSpacing(0);

    auto* mTop = new QWidget(manualStep);
    auto* mTopLay = new QHBoxLayout(mTop);
    mTopLay->setContentsMargins(24, 18, 24, 0);
    auto* mBack = new QPushButton(mTop);
    mBack->setFixedSize(36, 36);
    mBack->setCursor(Qt::PointingHandCursor);
    mBack->setToolTip(QStringLiteral("Kembali (Esc)"));
    mBack->setIcon(theme::makeIcon(theme::IconKind::Back));
    mBack->setIconSize(QSize(16, 16));
    mBack->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #F8FAFC; border: 1px solid #E2E8F0; border-radius: 18px; }"
        "QPushButton:hover { background-color: #EFF6FF; border-color: #BFDBFE; }"));
    connect(mBack, &QPushButton::clicked, this, [this]() { stepStack_->setCurrentIndex(0); });
    mTopLay->addWidget(mBack);
    mTopLay->addStretch();
    mRoot->addWidget(mTop);

    mRoot->addStretch();
    auto* mCenter = new QVBoxLayout();
    mCenter->setAlignment(Qt::AlignCenter);
    mCenter->setSpacing(12);

    auto* mTitle = new QLabel(QStringLiteral("Tambah Server STB"), manualStep);
    mTitle->setAlignment(Qt::AlignCenter);
    mTitle->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #0F172A;"));
    auto* mSub = new QLabel(QStringLiteral("Masukkan alamat IP dan port gRPC STB"), manualStep);
    mSub->setAlignment(Qt::AlignCenter);
    mSub->setStyleSheet(QStringLiteral("font-size: 13px; color: #64748B;"));

    manualEndpointEdit_ = new QLineEdit(manualStep);
    manualEndpointEdit_->setFixedWidth(300);
    manualEndpointEdit_->setFixedHeight(44);
    manualEndpointEdit_->setAlignment(Qt::AlignCenter);
    manualEndpointEdit_->setPlaceholderText(QStringLiteral("127.0.0.1:50051"));
    manualEndpointEdit_->setStyleSheet(QStringLiteral(
        "QLineEdit { background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 12px; font-size: 15px; color: #0F172A; }"
        "QLineEdit:focus { border: 2px solid #2563EB; }"));

    auto saveManual = [this]() {
        const QString input = manualEndpointEdit_->text().trimmed();
        if (input.isEmpty()) return;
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
        stepStack_->setCurrentIndex(0);
    };
    connect(manualEndpointEdit_, &QLineEdit::returnPressed, this, saveManual);

    mCenter->addWidget(mTitle);
    mCenter->addWidget(mSub);
    mCenter->addSpacing(8);
    mCenter->addWidget(manualEndpointEdit_, 0, Qt::AlignCenter);
    mRoot->addLayout(mCenter);
    mRoot->addStretch();

    auto* mSaveBtn = new QPushButton(QStringLiteral("Tambahkan Server"), manualStep);
    mSaveBtn->setMinimumHeight(48);
    mSaveBtn->setCursor(Qt::PointingHandCursor);
    mSaveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #2563EB; color: #FFFFFF; border: none; border-radius: 0px; font-size: 14px; font-weight: 600; }"
        "QPushButton:hover { background-color: #1D4ED8; }"));
    connect(mSaveBtn, &QPushButton::clicked, this, saveManual);
    mRoot->addWidget(mSaveBtn);
    stepStack_->addWidget(manualStep);

    // =========================================================================
    // STEP 4: Database Seeder (Halaman Sendiri)
    // =========================================================================
    auto* seederStep = new QWidget(stepStack_);
    seederStep->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* sRoot = new QVBoxLayout(seederStep);
    sRoot->setContentsMargins(0, 0, 0, 0);
    sRoot->setSpacing(0);

    auto* sTop = new QWidget(seederStep);
    auto* sTopLay = new QHBoxLayout(sTop);
    sTopLay->setContentsMargins(24, 18, 24, 0);
    auto* sBack = new QPushButton(sTop);
    sBack->setFixedSize(36, 36);
    sBack->setCursor(Qt::PointingHandCursor);
    sBack->setToolTip(QStringLiteral("Kembali (Esc)"));
    sBack->setIcon(theme::makeIcon(theme::IconKind::Back));
    sBack->setIconSize(QSize(16, 16));
    sBack->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #F8FAFC; border: 1px solid #E2E8F0; border-radius: 18px; }"
        "QPushButton:hover { background-color: #EFF6FF; border-color: #BFDBFE; }"));
    connect(sBack, &QPushButton::clicked, this, [this]() { stepStack_->setCurrentIndex(0); });
    sTopLay->addWidget(sBack);
    sTopLay->addStretch();
    sRoot->addWidget(sTop);

    sRoot->addStretch();
    auto* sCenter = new QVBoxLayout();
    sCenter->setAlignment(Qt::AlignCenter);
    sCenter->setSpacing(12);

    auto* sTitle = new QLabel(QStringLiteral("Database Seeder"), seederStep);
    sTitle->setAlignment(Qt::AlignCenter);
    sTitle->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #0F172A;"));
    auto* sSub = new QLabel(QStringLiteral("Masukkan PIN Admin untuk menjalankan seeder"), seederStep);
    sSub->setAlignment(Qt::AlignCenter);
    sSub->setStyleSheet(QStringLiteral("font-size: 13px; color: #64748B;"));

    seederPinEdit_ = new QLineEdit(seederStep);
    seederPinEdit_->setFixedWidth(260);
    seederPinEdit_->setFixedHeight(44);
    seederPinEdit_->setEchoMode(QLineEdit::Password);
    seederPinEdit_->setAlignment(Qt::AlignCenter);
    seederPinEdit_->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,6}")), seederStep));
    seederPinEdit_->setPlaceholderText(QStringLiteral("PIN Admin (6 digit)"));
    seederPinEdit_->setStyleSheet(QStringLiteral(
        "QLineEdit { background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 12px; font-size: 15px; color: #0F172A; }"
        "QLineEdit:focus { border: 2px solid #2563EB; }"));

    seederDemoCheck_ = new QCheckBox(QStringLiteral("Sertakan data demo (log cetak)"), seederStep);
    seederDemoCheck_->setStyleSheet(QStringLiteral("font-size: 13px; color: #334155;"));

    auto runSeederAction = [this]() {
        const QString host = selectedEndpoint_.section(':', 0, 0);
        bool okPort = false;
        quint16 port = selectedEndpoint_.section(':', 1, 1).toUShort(&okPort);
        if (!okPort) port = 50051;
        const QString pin = seederPinEdit_->text();
        const bool demo = seederDemoCheck_->isChecked();
        stepStack_->setCurrentIndex(0);
        emit seederRequested(host, port, pin, demo);
    };
    connect(seederPinEdit_, &QLineEdit::returnPressed, this, runSeederAction);

    sCenter->addWidget(sTitle);
    sCenter->addWidget(sSub);
    sCenter->addSpacing(8);
    sCenter->addWidget(seederPinEdit_, 0, Qt::AlignCenter);
    sCenter->addWidget(seederDemoCheck_, 0, Qt::AlignCenter);
    sRoot->addLayout(sCenter);
    sRoot->addStretch();

    auto* sSaveBtn = new QPushButton(QStringLiteral("Jalankan Seeder"), seederStep);
    sSaveBtn->setMinimumHeight(48);
    sSaveBtn->setCursor(Qt::PointingHandCursor);
    sSaveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #2563EB; color: #FFFFFF; border: none; border-radius: 0px; font-size: 14px; font-weight: 600; }"
        "QPushButton:hover { background-color: #1D4ED8; }"));
    connect(sSaveBtn, &QPushButton::clicked, this, runSeederAction);
    sRoot->addWidget(sSaveBtn);
    stepStack_->addWidget(seederStep);

    root->addWidget(stepStack_);

    QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
    selectedEndpoint_ = settings.value(QStringLiteral("lastTarget")).toString();
    rebuildServerCards();

    auto* escShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(escShortcut, &QShortcut::activated, this, [this]() {
        if (stepStack_->currentIndex() == 2) {
            clearPinBoxes();
            pinErrorLabel_->setVisible(false);
            stepStack_->setCurrentIndex(1);
            usernameEdit_->setFocus();
        } else if (stepStack_->currentIndex() == 1 || stepStack_->currentIndex() == 3 || stepStack_->currentIndex() == 4) {
            resetToConnect();
        }
    });
}

void AuthPage::openManualAdd() {
    const QString fallback = selectedEndpoint_.isEmpty() ? QStringLiteral("127.0.0.1:50051") : selectedEndpoint_;
    manualEndpointEdit_->setText(fallback);
    stepStack_->setCurrentIndex(3);
    manualEndpointEdit_->setFocus();
    manualEndpointEdit_->selectAll();
}

void AuthPage::upsertServer(const printedge::core::scan::DiscoveredServer& srv) {
    const QString endpoint = QStringLiteral("%1:%2").arg(srv.host).arg(srv.port);
    for (auto& existing : servers_) {
        if (existing.name == srv.name && existing.port == srv.port) {
            if (existing.printerCount != srv.printerCount) {
                existing.printerCount = srv.printerCount;
                rebuildServerCards();
            }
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
        auto* emptyRow = new QFrame(this);
        emptyRow->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border-bottom: 1px solid #E2E8F0;"));
        auto* lay = new QHBoxLayout(emptyRow);
        lay->setContentsMargins(28, 18, 28, 18);
        auto* empty = new QLabel(QStringLiteral("Memindai jaringan..."), emptyRow);
        empty->setObjectName(QStringLiteral("CardMeta"));
        auto* addBtn = new QPushButton(emptyRow);
        addBtn->setObjectName(QStringLiteral("IconBtn"));
        addBtn->setIcon(theme::makeIcon(theme::IconKind::Plus));
        addBtn->setIconSize(QSize(16, 16));
        addBtn->setToolTip(QStringLiteral("Tambah Manual"));
        connect(addBtn, &QPushButton::clicked, this, &AuthPage::openManualAdd);
        lay->addWidget(empty, 1);
        lay->addWidget(addBtn);
        cardsLayout_->addWidget(emptyRow);
        cardsLayout_->addStretch();
        return;
    }

    for (const auto& srv : servers_) {
        const QString endpoint = QStringLiteral("%1:%2").arg(srv.host).arg(srv.port);

        auto* rowFrame = new QFrame(this);
        rowFrame->setObjectName(QStringLiteral("ServerRow"));
        rowFrame->setCursor(Qt::PointingHandCursor);
        rowFrame->setProperty("host", srv.host);
        rowFrame->setProperty("port", srv.port);
        rowFrame->setProperty("serverName", srv.name);
        rowFrame->setProperty("endpoint", endpoint);
        rowFrame->installEventFilter(this);
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#ServerRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
            "QFrame#ServerRow:hover { background-color: #F8FAFC; }"));

        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 16, 28, 16);
        row->setSpacing(14);

        auto* iconLbl = new QLabel(rowFrame);
        iconLbl->setPixmap(theme::makeIcon(theme::IconKind::Scan, QColor(QStringLiteral("#2563EB"))).pixmap(22, 22));

        auto* col = new QVBoxLayout();
        col->setSpacing(2);
        auto* name = new QLabel(srv.name, rowFrame);
        name->setObjectName(QStringLiteral("CardTitle"));
        auto* host = new QLabel(endpoint, rowFrame);
        host->setObjectName(QStringLiteral("CardMeta"));
        col->addWidget(name);
        col->addWidget(host);

        auto* onlineLbl = new QLabel(
            QStringLiteral("● Online · %1 Printer").arg(srv.printerCount), rowFrame);
        onlineLbl->setStyleSheet(QStringLiteral(
            "color: #059669; font-size: 12px; font-weight: 600;"));

        row->addWidget(iconLbl);
        row->addLayout(col);
        row->addStretch();
        row->addWidget(onlineLbl);
        cardsLayout_->addWidget(rowFrame);
    }
    cardsLayout_->addStretch();
}

void AuthPage::goToUsernameStep(const QString& host, quint16 port, const QString& serverName, const QString& label) {
    Q_UNUSED(label);
    targetHost_ = host;
    targetPort_ = port;
    targetServerName_ = serverName.isEmpty() ? host : serverName;
    userErrorLabel_->setVisible(false);
    stepStack_->setCurrentIndex(1);
    usernameEdit_->setFocus();
    usernameEdit_->selectAll();
}

void AuthPage::goToPinStep() {
    enteredUsername_ = usernameEdit_->text().trimmed();
    if (enteredUsername_.isEmpty()) {
        setUsernameError(QStringLiteral("Username tidak boleh kosong."));
        return;
    }
    userErrorLabel_->setVisible(false);
    emit checkUsernameRequested(targetHost_, targetPort_, enteredUsername_);
}

void AuthPage::proceedToPinStep() {
    userErrorLabel_->setVisible(false);
    pinAvatar_->setText(enteredUsername_.left(1).toUpper());
    pinUserLabel_->setText(QStringLiteral("%1 · %2:%3").arg(enteredUsername_, targetHost_).arg(targetPort_));
    pinErrorLabel_->setVisible(false);
    clearPinBoxes();
    stepStack_->setCurrentIndex(2);
    if (!pinBoxes_.isEmpty()) pinBoxes_[0]->setFocus();
}

void AuthPage::setUsernameError(const QString& message) {
    userErrorLabel_->setText(message);
    userErrorLabel_->setVisible(!message.isEmpty());
    usernameEdit_->setFocus();
    usernameEdit_->selectAll();
}

void AuthPage::resetToConnect() {
    clearPinBoxes();
    pinErrorLabel_->setVisible(false);
    userErrorLabel_->setVisible(false);
    stepStack_->setCurrentIndex(0);
}

void AuthPage::submitPin() {
    QString pin;
    for (auto* box : pinBoxes_) pin.append(box->text());
    if (pin.size() < 6) {
        setPinError(QStringLiteral("Masukkan 6 digit PIN."));
        return;
    }
    emit loginRequested(targetHost_, targetPort_, targetServerName_, enteredUsername_, pin);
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
    if (event->type() == QEvent::MouseButtonRelease &&
        watched->objectName() == QStringLiteral("ServerRow")) {
        const QString host = watched->property("host").toString();
        const quint16 port = static_cast<quint16>(watched->property("port").toUInt());
        const QString serverName = watched->property("serverName").toString();
        const QString endpoint = watched->property("endpoint").toString();
        selectedEndpoint_ = endpoint;
        connectStatus_->setVisible(false);
        QSettings settings(QStringLiteral("PrintEdge"), QStringLiteral("Client"));
        settings.setValue(QStringLiteral("lastTarget"), endpoint);
        goToUsernameStep(host, port, serverName, endpoint);
        return true;
    }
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
