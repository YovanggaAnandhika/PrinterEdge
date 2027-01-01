#include "app/ui/pages/accounts/page.hpp"
#include "app/ui/theme/icons.hpp"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>

namespace printedge::ui::pages {

AccountsPage::AccountsPage(printedge::services::auth::AuthService* authService, QWidget* parent)
    : QWidget(parent), authService_(authService) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    viewStack_ = new QStackedWidget(this);

    auto* listPage = new QWidget(viewStack_);
    auto* listPageLay = new QVBoxLayout(listPage);
    listPageLay->setContentsMargins(0, 0, 0, 0);
    listPageLay->setSpacing(0);

    auto* actionBar = new QFrame(listPage);
    actionBar->setObjectName(QStringLiteral("ActionBar"));
    actionBar->setStyleSheet(QStringLiteral("QFrame#ActionBar { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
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

    formPage_ = new AccountFormPage(authService_, viewStack_);
    connect(formPage_, &AccountFormPage::backRequested, this, &AccountsPage::backToList);
    connect(formPage_, &AccountFormPage::saved, this, [this]() {
        backToList();
        setStatus(QStringLiteral("Akun tersimpan."));
        refresh();
    });
    viewStack_->addWidget(formPage_);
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
        row->setStyleSheet(QStringLiteral("background: #FFFFFF; border-bottom: 2px solid #0F172A;"));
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
                "QMenu { background-color: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; padding: 0px; }"
                "QMenu::item { padding: 10px 20px; color: #0F172A; font-weight: 700; }"
                "QMenu::item:selected { background-color: #0F172A; color: #FFFFFF; }"
                "QMenu::separator { height: 2px; background-color: #0F172A; margin: 0px; }"));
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
            "QFrame#AccountRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"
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
    formPage_->open(username, isAdmin, isEdit);
    viewStack_->setCurrentIndex(1);
    emit breadcrumbChanged(isEdit ? QStringLiteral("Pengaturan  /  Akun  /  Edit Akun")
                                  : QStringLiteral("Pengaturan  /  Akun  /  Tambah Akun"));
}

void AccountsPage::onAddAccount() {
    openForm(QString(), false, false);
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
