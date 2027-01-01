#include "app/ui/pages/profile/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

namespace printedge::ui::pages {

ProfilePage::ProfilePage(printedge::services::auth::AuthService* authService, QWidget* parent)
    : QWidget(parent), authService_(authService) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* pageHead = new QFrame(this);
    pageHead->setObjectName(QStringLiteral("PageHead"));
    pageHead->setStyleSheet(QStringLiteral(
        "QFrame#PageHead { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* hCol = new QVBoxLayout(pageHead);
    hCol->setContentsMargins(28, 16, 28, 14);
    hCol->setSpacing(2);
    auto* hTitle = new QLabel(QStringLiteral("Profil"), pageHead);
    hTitle->setObjectName(QStringLiteral("PageTitle"));
    auto* hSub = new QLabel(QStringLiteral("Akun & Keamanan PIN"), pageHead);
    hSub->setObjectName(QStringLiteral("PageSub"));
    hCol->addWidget(hTitle);
    hCol->addWidget(hSub);
    root->addWidget(pageHead);

    auto* body = new QWidget(this);
    body->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* bodyLay = new QVBoxLayout(body);
    bodyLay->setContentsMargins(0, 0, 0, 0);
    bodyLay->setSpacing(0);

    // User header row (edge-to-edge)
    auto* userRowFrame = new QFrame(body);
    userRowFrame->setObjectName(QStringLiteral("UserRow"));
    userRowFrame->setStyleSheet(QStringLiteral(
        "QFrame#UserRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* userRow = new QHBoxLayout(userRowFrame);
    userRow->setContentsMargins(28, 18, 28, 18);
    userRow->setSpacing(14);
    avatarLbl_ = new QLabel(QStringLiteral("U"), userRowFrame);
    avatarLbl_->setObjectName(QStringLiteral("Avatar"));
    avatarLbl_->setFixedSize(48, 48);
    avatarLbl_->setAlignment(Qt::AlignCenter);
    avatarLbl_->setStyleSheet(QStringLiteral(
        "background-color: #FFE500; color: #0F172A; border: 2px solid #0F172A; border-radius: 0px; font-size: 18px; font-weight: 900;"));

    auto* infoCol = new QVBoxLayout();
    infoCol->setSpacing(2);
    usernameLbl_ = new QLabel(QStringLiteral("user"), userRowFrame);
    usernameLbl_->setObjectName(QStringLiteral("CardTitle"));
    roleLbl_ = new QLabel(QStringLiteral("User"), userRowFrame);
    roleLbl_->setObjectName(QStringLiteral("CardMeta"));
    infoCol->addWidget(usernameLbl_);
    infoCol->addWidget(roleLbl_);

    userRow->addWidget(avatarLbl_);
    userRow->addLayout(infoCol);
    userRow->addStretch();
    bodyLay->addWidget(userRowFrame);

    // Self Change PIN Section (edge-to-edge, no card)
    auto* pinSection = new QFrame(body);
    pinSection->setObjectName(QStringLiteral("PinSection"));
    pinSection->setStyleSheet(QStringLiteral(
        "QFrame#PinSection { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* pcLay = new QVBoxLayout(pinSection);
    pcLay->setContentsMargins(28, 20, 28, 20);
    pcLay->setSpacing(12);

    auto* pcTitle = new QLabel(QStringLiteral("Ganti PIN Saya"), pinSection);
    pcTitle->setObjectName(QStringLiteral("CardTitle"));
    pcTitle->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    pcLay->addWidget(pcTitle);

    auto* digitVal = new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,6}")), this);

    auto* formRow = new QHBoxLayout();
    formRow->setSpacing(10);
    curPinEdit_ = new QLineEdit(pinSection);
    curPinEdit_->setEchoMode(QLineEdit::Password);
    curPinEdit_->setValidator(digitVal);
    curPinEdit_->setPlaceholderText(QStringLiteral("PIN saat ini (6 digit)"));

    newPinEdit_ = new QLineEdit(pinSection);
    newPinEdit_->setEchoMode(QLineEdit::Password);
    newPinEdit_->setValidator(digitVal);
    newPinEdit_->setPlaceholderText(QStringLiteral("PIN baru (6 digit)"));

    formRow->addWidget(curPinEdit_, 1);
    formRow->addWidget(newPinEdit_, 1);
    pcLay->addLayout(formRow);

    bodyLay->addWidget(pinSection);
    bodyLay->addStretch();

    statusLbl_ = new QLabel(body);
    statusLbl_->setContentsMargins(28, 10, 28, 10);
    statusLbl_->setVisible(false);
    bodyLay->addWidget(statusLbl_);

    auto* saveBtn = new QPushButton(QStringLiteral("Simpan PIN"), body);
    saveBtn->setMinimumHeight(48);
    saveBtn->setCursor(Qt::PointingHandCursor);
    saveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFE500; color: #0F172A; border: none; border-top: 2px solid #0F172A; border-radius: 0px; font-size: 14px; font-weight: 900; }"
        "QPushButton:hover { background-color: #FACC15; }"
        "QPushButton:pressed { background-color: #EAB308; }"));
    connect(saveBtn, &QPushButton::clicked, this, &ProfilePage::onSavePin);
    bodyLay->addWidget(saveBtn);

    root->addWidget(body, 1);
}

void ProfilePage::refresh() {
    const QString uname = authService_->username().isEmpty() ? QStringLiteral("user") : authService_->username();
    avatarLbl_->setText(uname.left(1).toUpper());
    usernameLbl_->setText(uname);
    roleLbl_->setText(authService_->isAdmin() ? QStringLiteral("Administrator") : QStringLiteral("User"));
    curPinEdit_->clear();
    newPinEdit_->clear();
    statusLbl_->setVisible(false);
}

void ProfilePage::onSavePin() {
    if (newPinEdit_->text().size() < 4) {
        statusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px;"));
        statusLbl_->setText(QStringLiteral("PIN baru minimal 4 digit."));
        statusLbl_->setVisible(true);
        return;
    }

    QString err;
    if (!authService_->changePassword(curPinEdit_->text(), newPinEdit_->text(), err)) {
        statusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px;"));
        statusLbl_->setText(err);
        statusLbl_->setVisible(true);
        return;
    }

    curPinEdit_->clear();
    newPinEdit_->clear();
    statusLbl_->setStyleSheet(QStringLiteral("color: #047857; font-size: 12px;"));
    statusLbl_->setText(QStringLiteral("PIN berhasil diperbarui."));
    statusLbl_->setVisible(true);
}

} // namespace printedge::ui::pages
