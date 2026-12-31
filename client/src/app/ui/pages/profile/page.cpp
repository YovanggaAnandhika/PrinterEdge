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

    auto* body = new QWidget(this);
    auto* bodyLay = new QVBoxLayout(body);
    bodyLay->setContentsMargins(28, 20, 28, 24);
    bodyLay->setSpacing(18);

    auto* hCol = new QVBoxLayout();
    hCol->setSpacing(2);
    auto* hTitle = new QLabel(QStringLiteral("Profil"), body);
    hTitle->setObjectName(QStringLiteral("PageTitle"));
    auto* hSub = new QLabel(QStringLiteral("Akun & Keamanan PIN"), body);
    hSub->setObjectName(QStringLiteral("PageSub"));
    hCol->addWidget(hTitle);
    hCol->addWidget(hSub);
    bodyLay->addLayout(hCol);

    // User header row
    auto* userRow = new QHBoxLayout();
    userRow->setSpacing(14);
    avatarLbl_ = new QLabel(QStringLiteral("U"), body);
    avatarLbl_->setObjectName(QStringLiteral("Avatar"));
    avatarLbl_->setFixedSize(48, 48);
    avatarLbl_->setAlignment(Qt::AlignCenter);
    avatarLbl_->setStyleSheet(QStringLiteral(
        "background-color: #EFF6FF; color: #1D4ED8; border: 1px solid #BFDBFE; border-radius: 24px; font-size: 18px; font-weight: 700;"));

    auto* infoCol = new QVBoxLayout();
    infoCol->setSpacing(2);
    usernameLbl_ = new QLabel(QStringLiteral("user"), body);
    usernameLbl_->setObjectName(QStringLiteral("CardTitle"));
    roleLbl_ = new QLabel(QStringLiteral("User"), body);
    roleLbl_->setObjectName(QStringLiteral("CardMeta"));
    infoCol->addWidget(usernameLbl_);
    infoCol->addWidget(roleLbl_);

    userRow->addWidget(avatarLbl_);
    userRow->addLayout(infoCol);
    userRow->addStretch();
    bodyLay->addLayout(userRow);

    // Self Change PIN Card
    auto* pinCard = new QFrame(body);
    pinCard->setObjectName(QStringLiteral("Card"));
    auto* pcLay = new QVBoxLayout(pinCard);
    pcLay->setContentsMargins(20, 18, 20, 18);
    pcLay->setSpacing(12);

    auto* pcTitle = new QLabel(QStringLiteral("Ganti PIN Saya"), pinCard);
    pcTitle->setObjectName(QStringLiteral("CardTitle"));
    pcLay->addWidget(pcTitle);

    auto* digitVal = new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,6}")), this);

    auto* formRow = new QHBoxLayout();
    formRow->setSpacing(10);
    curPinEdit_ = new QLineEdit(pinCard);
    curPinEdit_->setEchoMode(QLineEdit::Password);
    curPinEdit_->setValidator(digitVal);
    curPinEdit_->setPlaceholderText(QStringLiteral("PIN saat ini (6 digit)"));

    newPinEdit_ = new QLineEdit(pinCard);
    newPinEdit_->setEchoMode(QLineEdit::Password);
    newPinEdit_->setValidator(digitVal);
    newPinEdit_->setPlaceholderText(QStringLiteral("PIN baru (6 digit)"));

    auto* saveBtn = new QPushButton(pinCard);
    saveBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
    saveBtn->setIcon(theme::makeIcon(theme::IconKind::Save, QColor(QStringLiteral("#FFFFFF"))));
    saveBtn->setIconSize(QSize(16, 16));
    saveBtn->setToolTip(QStringLiteral("Simpan PIN"));
    connect(saveBtn, &QPushButton::clicked, this, &ProfilePage::onSavePin);

    formRow->addWidget(curPinEdit_, 1);
    formRow->addWidget(newPinEdit_, 1);
    formRow->addWidget(saveBtn);
    pcLay->addLayout(formRow);

    statusLbl_ = new QLabel(pinCard);
    statusLbl_->setVisible(false);
    pcLay->addWidget(statusLbl_);

    bodyLay->addWidget(pinCard);
    bodyLay->addStretch();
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
