#include "app/ui/pages/auth/seeder.hpp"
#include "app/ui/theme/icons.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

namespace printedge::ui::pages {

SeederStep::SeederStep(QWidget* parent) : QWidget(parent) {
    setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* top = new QWidget(this);
    auto* topLay = new QHBoxLayout(top);
    topLay->setContentsMargins(24, 18, 24, 0);
    auto* backBtn = new QPushButton(top);
    backBtn->setFixedSize(36, 36);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setToolTip(QStringLiteral("Kembali (Esc)"));
    backBtn->setIcon(theme::makeIcon(theme::IconKind::Back));
    backBtn->setIconSize(QSize(16, 16));
    backBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; }"
        "QPushButton:hover { background-color: #FFE500; }"));
    connect(backBtn, &QPushButton::clicked, this, &SeederStep::backRequested);
    topLay->addWidget(backBtn);
    topLay->addStretch();
    root->addWidget(top);

    root->addStretch();
    auto* center = new QVBoxLayout();
    center->setAlignment(Qt::AlignCenter);
    center->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("Database Seeder"), this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #0F172A;"));
    auto* sub = new QLabel(QStringLiteral("Masukkan PIN Admin untuk menjalankan seeder"), this);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet(QStringLiteral("font-size: 13px; color: #64748B;"));

    pinEdit_ = new QLineEdit(this);
    pinEdit_->setFixedWidth(260);
    pinEdit_->setFixedHeight(44);
    pinEdit_->setEchoMode(QLineEdit::Password);
    pinEdit_->setAlignment(Qt::AlignCenter);
    pinEdit_->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,6}")), this));
    pinEdit_->setPlaceholderText(QStringLiteral("PIN Admin (6 digit)"));
    pinEdit_->setStyleSheet(QStringLiteral(
        "QLineEdit { background: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; font-size: 15px; font-weight: 700; color: #0F172A; }"
        "QLineEdit:focus { background: #FEFCE8; border: 2px solid #0F172A; }"));
    connect(pinEdit_, &QLineEdit::returnPressed, this, &SeederStep::submit);

    demoCheck_ = new QCheckBox(QStringLiteral("Sertakan data demo (log cetak)"), this);
    demoCheck_->setStyleSheet(QStringLiteral("font-size: 13px; color: #334155;"));

    center->addWidget(title);
    center->addWidget(sub);
    center->addSpacing(8);
    center->addWidget(pinEdit_, 0, Qt::AlignCenter);
    center->addWidget(demoCheck_, 0, Qt::AlignCenter);
    root->addLayout(center);
    root->addStretch();

    auto* saveBtn = new QPushButton(QStringLiteral("Jalankan Seeder"), this);
    saveBtn->setMinimumHeight(48);
    saveBtn->setCursor(Qt::PointingHandCursor);
    saveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFE500; color: #0F172A; border: none; border-top: 2px solid #0F172A; border-radius: 0px; font-size: 14px; font-weight: 900; }"
        "QPushButton:hover { background-color: #FACC15; }"));
    connect(saveBtn, &QPushButton::clicked, this, &SeederStep::submit);
    root->addWidget(saveBtn);
}

void SeederStep::prepare() {
    pinEdit_->clear();
    demoCheck_->setChecked(false);
    pinEdit_->setFocus();
}

void SeederStep::submit() {
    emit seederSubmitted(pinEdit_->text(), demoCheck_->isChecked());
}

} // namespace printedge::ui::pages
