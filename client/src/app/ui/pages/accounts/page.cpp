#include "app/ui/pages/accounts/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QScrollArea>

namespace printedge::ui::pages {

AccountsPage::AccountsPage(printedge::services::auth::AuthService* authService, QWidget* parent)
    : QWidget(parent), authService_(authService) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* actionBar = new QFrame(this);
    actionBar->setObjectName(QStringLiteral("ActionBar"));
    actionBar->setStyleSheet(QStringLiteral("QFrame#ActionBar { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
    auto* topLay = new QHBoxLayout(actionBar);
    topLay->setContentsMargins(28, 14, 28, 14);
    topLay->setSpacing(10);

    auto* hCol = new QVBoxLayout();
    hCol->setSpacing(2);
    auto* hTitle = new QLabel(QStringLiteral("Akun"), actionBar);
    hTitle->setObjectName(QStringLiteral("PageTitle"));
    auto* hint = new QLabel(QStringLiteral("Manajemen Pengguna"), actionBar);
    hint->setObjectName(QStringLiteral("PageSub"));
    hCol->addWidget(hTitle);
    hCol->addWidget(hint);

    auto* addBtn = new QPushButton(actionBar);
    addBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
    addBtn->setIcon(theme::makeIcon(theme::IconKind::Plus, QColor(QStringLiteral("#FFFFFF"))));
    addBtn->setIconSize(QSize(16, 16));
    addBtn->setToolTip(QStringLiteral("Tambah Akun"));
    connect(addBtn, &QPushButton::clicked, this, &AccountsPage::onAddAccount);

    auto* refreshBtn = new QPushButton(actionBar);
    refreshBtn->setObjectName(QStringLiteral("IconBtn"));
    refreshBtn->setIcon(theme::makeIcon(theme::IconKind::Refresh));
    refreshBtn->setIconSize(QSize(16, 16));
    refreshBtn->setToolTip(QStringLiteral("Refresh"));
    connect(refreshBtn, &QPushButton::clicked, this, &AccountsPage::refresh);

    topLay->addLayout(hCol);
    topLay->addStretch();
    topLay->addWidget(addBtn);
    topLay->addWidget(refreshBtn);
    root->addWidget(actionBar);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border: none;"));
    auto* content = new QWidget(scroll);
    content->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    listLayout_ = new QVBoxLayout(content);
    listLayout_->setContentsMargins(0, 0, 0, 0);
    listLayout_->setSpacing(0);
    scroll->setWidget(content);
    root->addWidget(scroll, 1);

    statusLbl_ = new QLabel(this);
    statusLbl_->setContentsMargins(28, 10, 28, 10);
    statusLbl_->setVisible(false);
    root->addWidget(statusLbl_);
}

void AccountsPage::refresh() {
    while (listLayout_->count() > 0) {
        QLayoutItem* item = listLayout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (!authService_->isAdmin()) {
        auto* row = new QFrame(this);
        row->setStyleSheet(QStringLiteral("background: #FFFFFF; border-bottom: 1px solid #E2E8F0;"));
        auto* lay = new QHBoxLayout(row);
        lay->setContentsMargins(28, 20, 28, 20);
        auto* lbl = new QLabel(QStringLiteral("Akses Admin diperlukan."), row);
        lbl->setObjectName(QStringLiteral("CardMeta"));
        lay->addWidget(lbl);
        listLayout_->addWidget(row);
        listLayout_->addStretch();
        return;
    }

    QVector<printedge::services::auth::AccountItem> accounts;
    QString err;
    if (!authService_->listAccounts(accounts, err)) {
        setStatus(err, true);
        return;
    }
    statusLbl_->setVisible(false);

    for (const auto& acc : accounts) {
        auto* rowFrame = new QFrame(this);
        rowFrame->setObjectName(QStringLiteral("AccountRow"));
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#AccountRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"
            "QFrame#AccountRow:hover { background-color: #F8FAFC; }"));

        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 14, 28, 14);
        row->setSpacing(12);

        auto* avatar = new QLabel(acc.username.left(1).toUpper(), rowFrame);
        avatar->setObjectName(QStringLiteral("Avatar"));
        avatar->setFixedSize(32, 32);
        avatar->setAlignment(Qt::AlignCenter);

        auto* nameLbl = new QLabel(acc.username, rowFrame);
        nameLbl->setObjectName(QStringLiteral("CardTitle"));

        auto* roleLbl = new QLabel(acc.isAdmin ? QStringLiteral("Admin") : QStringLiteral("User"), rowFrame);
        roleLbl->setStyleSheet(acc.isAdmin
                                   ? QStringLiteral("color: #1D4ED8; font-size: 12px; font-weight: 600;")
                                   : QStringLiteral("color: #059669; font-size: 12px; font-weight: 600;"));

        row->addWidget(avatar);
        row->addWidget(nameLbl);
        row->addStretch();
        row->addWidget(roleLbl);

        if (acc.username != authService_->username()) {
            auto* delBtn = new QPushButton(rowFrame);
            delBtn->setObjectName(QStringLiteral("IconDangerBtn"));
            delBtn->setIcon(theme::makeIcon(theme::IconKind::Detach, QColor(QStringLiteral("#DC2626"))));
            delBtn->setIconSize(QSize(14, 14));
            delBtn->setToolTip(QStringLiteral("Hapus Akun"));
            connect(delBtn, &QPushButton::clicked, this, [this, uname = acc.username]() {
                QString e;
                if (!authService_->deleteAccount(uname, e)) {
                    setStatus(e, true);
                    return;
                }
                refresh();
            });
            row->addWidget(delBtn);
        }

        listLayout_->addWidget(rowFrame);
    }
    listLayout_->addStretch();
}

void AccountsPage::onAddAccount() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Tambah / Update Akun"));
    dlg.setFixedWidth(340);

    auto* form = new QFormLayout(&dlg);
    auto* userEdit = new QLineEdit(&dlg);
    userEdit->setPlaceholderText(QStringLiteral("Username"));

    auto* roleCombo = new QComboBox(&dlg);
    roleCombo->addItems({QStringLiteral("User"), QStringLiteral("Admin")});

    auto* pinEdit = new QLineEdit(&dlg);
    pinEdit->setEchoMode(QLineEdit::Password);
    pinEdit->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,6}")), &dlg));
    pinEdit->setPlaceholderText(QStringLiteral("PIN 6 digit"));

    auto* saveBtn = new QPushButton(&dlg);
    saveBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
    saveBtn->setIcon(theme::makeIcon(theme::IconKind::Save, QColor(QStringLiteral("#FFFFFF"))));
    saveBtn->setIconSize(QSize(16, 16));
    connect(saveBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    form->addRow(QStringLiteral("Username:"), userEdit);
    form->addRow(QStringLiteral("Role:"), roleCombo);
    form->addRow(QStringLiteral("PIN:"), pinEdit);
    form->addRow(QString(), saveBtn);

    if (dlg.exec() != QDialog::Accepted) return;

    QString err;
    if (!authService_->createAccount(userEdit->text().trimmed(), roleCombo->currentIndex() == 1, pinEdit->text(), err)) {
        setStatus(err, true);
        return;
    }
    setStatus(QStringLiteral("Akun tersimpan."));
    refresh();
}

void AccountsPage::setStatus(const QString& msg, bool isError) {
    statusLbl_->setStyleSheet(isError ? QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;")
                                      : QStringLiteral("color: #047857; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
    statusLbl_->setText(msg);
    statusLbl_->setVisible(!msg.isEmpty());
}

} // namespace printedge::ui::pages
