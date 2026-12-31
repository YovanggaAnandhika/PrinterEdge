#include "app/ui/pages/accounts/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QScrollArea>

namespace printedge::ui::pages {

AccountsPage::AccountsPage(printedge::services::auth::AuthService* authService, QWidget* parent)
    : QWidget(parent), authService_(authService) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    viewStack_ = new QStackedWidget(this);

    // Page 0: Account List
    auto* listPage = new QWidget(viewStack_);
    auto* listPageLay = new QVBoxLayout(listPage);
    listPageLay->setContentsMargins(0, 0, 0, 0);
    listPageLay->setSpacing(0);

    auto* actionBar = new QFrame(listPage);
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
    listPageLay->addWidget(actionBar);

    auto* scroll = new QScrollArea(listPage);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet(QStringLiteral("background-color: #FFFFFF; border: none;"));
    auto* content = new QWidget(scroll);
    content->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    listLayout_ = new QVBoxLayout(content);
    listLayout_->setContentsMargins(0, 0, 0, 0);
    listLayout_->setSpacing(0);
    scroll->setWidget(content);
    listPageLay->addWidget(scroll, 1);

    statusLbl_ = new QLabel(listPage);
    statusLbl_->setContentsMargins(28, 10, 28, 10);
    statusLbl_->setVisible(false);
    listPageLay->addWidget(statusLbl_);
    viewStack_->addWidget(listPage);

    // Page 1: Create / Edit Account Page (edge-to-edge, full-width bottom Save)
    auto* formPage = new QWidget(viewStack_);
    formPage->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* formPageLay = new QVBoxLayout(formPage);
    formPageLay->setContentsMargins(0, 0, 0, 0);
    formPageLay->setSpacing(0);

    auto* formHead = new QFrame(formPage);
    formHead->setObjectName(QStringLiteral("FormHead"));
    formHead->setStyleSheet(QStringLiteral(
        "QFrame#FormHead { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
    auto* fhLay = new QHBoxLayout(formHead);
    fhLay->setContentsMargins(24, 16, 28, 16);
    fhLay->setSpacing(14);

    auto* backBtn = new QPushButton(formHead);
    backBtn->setFixedSize(36, 36);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setToolTip(QStringLiteral("Kembali ke Daftar Akun (Esc)"));
    backBtn->setIcon(theme::makeIcon(theme::IconKind::Back));
    backBtn->setIconSize(QSize(16, 16));
    backBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #F8FAFC; border: 1px solid #E2E8F0; border-radius: 18px; }"
        "QPushButton:hover { background-color: #EFF6FF; border-color: #BFDBFE; }"));
    connect(backBtn, &QPushButton::clicked, this, &AccountsPage::backToList);

    auto* fCol = new QVBoxLayout();
    fCol->setSpacing(2);
    formTitleLbl_ = new QLabel(QStringLiteral("Tambah Akun"), formHead);
    formTitleLbl_->setObjectName(QStringLiteral("PageTitle"));
    formSubLbl_ = new QLabel(QStringLiteral("Buat pengguna baru"), formHead);
    formSubLbl_->setObjectName(QStringLiteral("PageSub"));
    fCol->addWidget(formTitleLbl_);
    fCol->addWidget(formSubLbl_);

    fhLay->addWidget(backBtn);
    fhLay->addLayout(fCol, 1);
    formPageLay->addWidget(formHead);

    auto makeFieldRow = [&](const QString& title, const QString& hintText, QWidget* ctrl) {
        auto* rowFrame = new QFrame(formPage);
        rowFrame->setObjectName(QStringLiteral("FormRow"));
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#FormRow { background-color: #FFFFFF; border: none; border-bottom: 1px solid #E2E8F0; }"));
        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 18, 28, 18);
        row->setSpacing(16);
        auto* left = new QVBoxLayout();
        left->setSpacing(2);
        auto* lbl = new QLabel(title, rowFrame);
        lbl->setObjectName(QStringLiteral("CardTitle"));
        auto* sub = new QLabel(hintText, rowFrame);
        sub->setObjectName(QStringLiteral("CardMeta"));
        left->addWidget(lbl);
        left->addWidget(sub);
        row->addLayout(left, 1);
        row->addWidget(ctrl);
        formPageLay->addWidget(rowFrame);
    };

    userEdit_ = new QLineEdit(formPage);
    userEdit_->setFixedWidth(260);
    userEdit_->setPlaceholderText(QStringLiteral("Username"));

    roleCombo_ = new QComboBox(formPage);
    roleCombo_->setFixedWidth(260);
    roleCombo_->addItems({QStringLiteral("User"), QStringLiteral("Admin")});

    pinEdit_ = new QLineEdit(formPage);
    pinEdit_->setFixedWidth(260);
    pinEdit_->setEchoMode(QLineEdit::Password);
    pinEdit_->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,6}")), formPage));
    pinEdit_->setPlaceholderText(QStringLiteral("PIN 6 digit"));

    makeFieldRow(QStringLiteral("Username"), QStringLiteral("Identitas login pengguna"), userEdit_);
    makeFieldRow(QStringLiteral("Role"), QStringLiteral("Hak akses pada server PrintEdge"), roleCombo_);
    makeFieldRow(QStringLiteral("PIN"), QStringLiteral("Kode akses 6 digit angka"), pinEdit_);

    formPageLay->addStretch();

    formStatusLbl_ = new QLabel(formPage);
    formStatusLbl_->setContentsMargins(28, 10, 28, 10);
    formStatusLbl_->setVisible(false);
    formPageLay->addWidget(formStatusLbl_);

    auto* saveFullBtn = new QPushButton(QStringLiteral("Simpan Akun"), formPage);
    saveFullBtn->setMinimumHeight(48);
    saveFullBtn->setCursor(Qt::PointingHandCursor);
    saveFullBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #2563EB; color: #FFFFFF; border: none; border-radius: 0px; font-size: 14px; font-weight: 600; }"
        "QPushButton:hover { background-color: #1D4ED8; }"
        "QPushButton:pressed { background-color: #1E40AF; }"));
    connect(saveFullBtn, &QPushButton::clicked, this, &AccountsPage::onSaveForm);
    formPageLay->addWidget(saveFullBtn);

    viewStack_->addWidget(formPage);
    root->addWidget(viewStack_, 1);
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
        rowFrame->setCursor(Qt::PointingHandCursor);
        rowFrame->setProperty("accUsername", acc.username);
        rowFrame->setProperty("accIsAdmin", acc.isAdmin);
        rowFrame->installEventFilter(this);
        rowFrame->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(rowFrame, &QWidget::customContextMenuRequested, this, [this, rowFrame, acc](const QPoint& pos) {
            QMenu menu(this);
            menu.setStyleSheet(QStringLiteral(
                "QMenu { background-color: #FFFFFF; border: 1px solid #E2E8F0; padding: 4px; }"
                "QMenu::item { padding: 8px 16px; color: #0F172A; }"
                "QMenu::item:selected { background-color: #EFF6FF; color: #1D4ED8; }"));
            menu.addAction(QStringLiteral("Edit Akun"), this, [this, acc]() {
                openForm(acc.username, acc.isAdmin, true);
            });
            if (acc.username != authService_->username()) {
                menu.addSeparator();
                menu.addAction(QStringLiteral("Hapus Akun"), this, [this, uname = acc.username]() {
                    QString e;
                    if (!authService_->deleteAccount(uname, e)) {
                        setStatus(e, true);
                        return;
                    }
                    refresh();
                });
            }
            menu.exec(rowFrame->mapToGlobal(pos));
        });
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

void AccountsPage::backToList() {
    viewStack_->setCurrentIndex(0);
    emit breadcrumbChanged(QStringLiteral("Pengaturan  /  Akun"));
}

void AccountsPage::openForm(const QString& username, bool isAdmin, bool isEdit) {
    isEditMode_ = isEdit;
    formTitleLbl_->setText(isEdit ? QStringLiteral("Edit Akun") : QStringLiteral("Tambah Akun"));
    formSubLbl_->setText(isEdit ? QStringLiteral("Perbarui role atau PIN pengguna") : QStringLiteral("Buat pengguna baru"));
    userEdit_->setText(username);
    userEdit_->setReadOnly(isEdit);
    roleCombo_->setCurrentIndex(isAdmin ? 1 : 0);
    pinEdit_->clear();
    formStatusLbl_->setVisible(false);
    viewStack_->setCurrentIndex(1);
    emit breadcrumbChanged(isEdit ? QStringLiteral("Pengaturan  /  Akun  /  Edit Akun")
                                  : QStringLiteral("Pengaturan  /  Akun  /  Tambah Akun"));
}

void AccountsPage::onAddAccount() {
    openForm(QString(), false, false);
}

void AccountsPage::onSaveForm() {
    const QString uname = userEdit_->text().trimmed();
    if (uname.isEmpty()) {
        formStatusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
        formStatusLbl_->setText(QStringLiteral("Username wajib diisi."));
        formStatusLbl_->setVisible(true);
        return;
    }
    if (pinEdit_->text().size() < 4) {
        formStatusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
        formStatusLbl_->setText(QStringLiteral("PIN minimal 4 digit."));
        formStatusLbl_->setVisible(true);
        return;
    }

    QString err;
    if (!authService_->createAccount(uname, roleCombo_->currentIndex() == 1, pinEdit_->text(), err)) {
        formStatusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
        formStatusLbl_->setText(err);
        formStatusLbl_->setVisible(true);
        return;
    }
    backToList();
    setStatus(QStringLiteral("Akun tersimpan."));
    refresh();
}

bool AccountsPage::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonRelease) {
        const auto* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::LeftButton) {
            const QString uname = watched->property("accUsername").toString();
            if (!uname.isEmpty()) {
                openForm(uname, watched->property("accIsAdmin").toBool(), true);
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AccountsPage::setStatus(const QString& msg, bool isError) {
    statusLbl_->setStyleSheet(isError ? QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;")
                                      : QStringLiteral("color: #047857; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
    statusLbl_->setText(msg);
    statusLbl_->setVisible(!msg.isEmpty());
}

} // namespace printedge::ui::pages
