#include "app/ui/dialogs/seeder/dialog.hpp"
#include "app/ui/theme/icons.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace printedge::ui::dialogs {

SeederDialog::SeederDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("Seeder Server"));
    setModal(true);
    setFixedWidth(420);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("Card"));
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(20, 18, 20, 18);
    lay->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("Seeder Database"), card);
    title->setObjectName(QStringLiteral("CardTitle"));
    lay->addWidget(title);

    list_ = new QListWidget(card);
    list_->setFrameShape(QFrame::NoFrame);
    list_->setFixedHeight(92);
    list_->addItem(QStringLiteral("Data Dasar (Settings + Akun Default)"));
    list_->addItem(QStringLiteral("Demo (Data Dasar + Contoh Printer)"));
    list_->setCurrentRow(0);
    list_->installEventFilter(this);
    lay->addWidget(list_);

    pinEdit_ = new QLineEdit(card);
    pinEdit_->setEchoMode(QLineEdit::Password);
    pinEdit_->setMaxLength(6);
    pinEdit_->setPlaceholderText(QStringLiteral("PIN Admin (default: 000000)"));
    lay->addWidget(pinEdit_);

    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();

    auto* cancelBtn = new QPushButton(card);
    cancelBtn->setObjectName(QStringLiteral("IconBtn"));
    cancelBtn->setIcon(theme::makeIcon(theme::IconKind::Detach));
    cancelBtn->setIconSize(QSize(15, 15));
    cancelBtn->setToolTip(QStringLiteral("Batal"));
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    auto* okBtn = new QPushButton(card);
    okBtn->setObjectName(QStringLiteral("IconPrimaryBtn"));
    okBtn->setIcon(theme::makeIcon(theme::IconKind::Save, QColor(QStringLiteral("#FFFFFF"))));
    okBtn->setIconSize(QSize(16, 16));
    okBtn->setToolTip(QStringLiteral("Jalankan Seeder"));
    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(pinEdit_, &QLineEdit::returnPressed, this, &QDialog::accept);

    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(okBtn);
    lay->addLayout(btnRow);

    root->addWidget(card);
}

bool SeederDialog::isDemoMode() const {
    return list_->currentRow() == 1;
}

QString SeederDialog::adminPin() const {
    return pinEdit_->text().trimmed();
}

bool SeederDialog::eventFilter(QObject* watched, QEvent* event) {
    if (watched == list_ && event->type() == QEvent::KeyPress) {
        auto* ke = static_cast<QKeyEvent*>(event);
        if (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) {
            pinEdit_->setFocus();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

} // namespace printedge::ui::dialogs
