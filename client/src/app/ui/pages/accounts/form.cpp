#include "app/ui/pages/accounts/form.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

namespace printedge::ui::pages {

AccountFormPage::AccountFormPage(printedge::services::auth::AuthService* authService, QWidget* parent)
    : QWidget(parent), authService_(authService) {
    setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* head = new QFrame(this);
    head->setObjectName(QStringLiteral("FormHead"));
    head->setStyleSheet(QStringLiteral(
        "QFrame#FormHead { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* fhLay = new QHBoxLayout(head);
    fhLay->setContentsMargins(24, 16, 28, 16);
    fhLay->setSpacing(14);

    auto* backBtn = new QPushButton(head);
    backBtn->setFixedSize(36, 36);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setToolTip(QStringLiteral("Kembali ke Daftar Akun (Esc)"));
    backBtn->setIcon(theme::makeIcon(theme::IconKind::Back));
    backBtn->setIconSize(QSize(16, 16));
    backBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; }"
        "QPushButton:hover { background-color: #FFE500; }"));
    connect(backBtn, &QPushButton::clicked, this, &AccountFormPage::backRequested);

    auto* fCol = new QVBoxLayout();
    fCol->setSpacing(2);
    titleLbl_ = new QLabel(QStringLiteral("Tambah Akun"), head);
    titleLbl_->setObjectName(QStringLiteral("PageTitle"));
    subLbl_ = new QLabel(QStringLiteral("Buat pengguna baru"), head);
    subLbl_->setObjectName(QStringLiteral("PageSub"));
    fCol->addWidget(titleLbl_);
    fCol->addWidget(subLbl_);

    fhLay->addWidget(backBtn);
    fhLay->addLayout(fCol, 1);
    root->addWidget(head);

    auto addRow = [&](const QString& title, const QString& hint, QWidget* ctrl) {
        auto* rowFrame = new QFrame(this);
        rowFrame->setObjectName(QStringLiteral("FormRow"));
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#FormRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 18, 28, 18);
        row->setSpacing(16);
        auto* left = new QVBoxLayout();
        left->setSpacing(2);
        auto* lbl = new QLabel(title, rowFrame);
        lbl->setObjectName(QStringLiteral("CardTitle"));
        auto* sub = new QLabel(hint, rowFrame);
        sub->setObjectName(QStringLiteral("CardMeta"));
        left->addWidget(lbl);
        left->addWidget(sub);
        row->addLayout(left, 1);
        row->addWidget(ctrl);
        root->addWidget(rowFrame);
    };

    userEdit_ = new QLineEdit(this);
    userEdit_->setFixedWidth(260);
    userEdit_->setPlaceholderText(QStringLiteral("Username"));

    roleCombo_ = new QComboBox(this);
    roleCombo_->setFixedWidth(260);
    roleCombo_->addItems({QStringLiteral("User"), QStringLiteral("Admin")});

    pinEdit_ = new QLineEdit(this);
    pinEdit_->setFixedWidth(260);
    pinEdit_->setEchoMode(QLineEdit::Password);
    pinEdit_->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,6}")), this));
    pinEdit_->setPlaceholderText(QStringLiteral("PIN 6 digit"));

    addRow(QStringLiteral("Username"), QStringLiteral("Identitas login pengguna"), userEdit_);
    addRow(QStringLiteral("Role"), QStringLiteral("Hak akses pada server PrintEdge"), roleCombo_);
    addRow(QStringLiteral("PIN"), QStringLiteral("Kode akses 6 digit angka"), pinEdit_);

    root->addStretch();

    statusLbl_ = new QLabel(this);
    statusLbl_->setContentsMargins(28, 10, 28, 10);
    statusLbl_->setVisible(false);
    root->addWidget(statusLbl_);

    auto* saveBtn = new QPushButton(QStringLiteral("Simpan Akun"), this);
    saveBtn->setMinimumHeight(48);
    saveBtn->setCursor(Qt::PointingHandCursor);
    saveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFE500; color: #0F172A; border: none; border-top: 2px solid #0F172A; border-radius: 0px; font-size: 14px; font-weight: 900; }"
        "QPushButton:hover { background-color: #FACC15; }"
        "QPushButton:pressed { background-color: #EAB308; }"));
    connect(saveBtn, &QPushButton::clicked, this, &AccountFormPage::onSave);
    root->addWidget(saveBtn);
}

void AccountFormPage::open(const QString& username, bool isAdmin, bool isEdit) {
    titleLbl_->setText(isEdit ? QStringLiteral("Edit Akun") : QStringLiteral("Tambah Akun"));
    subLbl_->setText(isEdit ? QStringLiteral("Perbarui role atau PIN pengguna") : QStringLiteral("Buat pengguna baru"));
    userEdit_->setText(username);
    userEdit_->setReadOnly(isEdit);
    roleCombo_->setCurrentIndex(isAdmin ? 1 : 0);
    pinEdit_->clear();
    statusLbl_->setVisible(false);
}

void AccountFormPage::onSave() {
    const QString uname = userEdit_->text().trimmed();
    if (uname.isEmpty()) {
        statusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
        statusLbl_->setText(QStringLiteral("Username wajib diisi."));
        statusLbl_->setVisible(true);
        return;
    }
    if (pinEdit_->text().size() < 4) {
        statusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
        statusLbl_->setText(QStringLiteral("PIN minimal 4 digit."));
        statusLbl_->setVisible(true);
        return;
    }

    QString err;
    if (!authService_->createAccount(uname, roleCombo_->currentIndex() == 1, pinEdit_->text(), err)) {
        statusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
        statusLbl_->setText(err);
        statusLbl_->setVisible(true);
        return;
    }
    emit saved();
}

} // namespace printedge::ui::pages
