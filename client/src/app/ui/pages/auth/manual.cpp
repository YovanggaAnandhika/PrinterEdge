#include "app/ui/pages/auth/manual.hpp"
#include "app/ui/theme/icons.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace printedge::ui::pages {

ManualServerStep::ManualServerStep(QWidget* parent) : QWidget(parent) {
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
    connect(backBtn, &QPushButton::clicked, this, &ManualServerStep::backRequested);
    topLay->addWidget(backBtn);
    topLay->addStretch();
    root->addWidget(top);

    root->addStretch();
    auto* center = new QVBoxLayout();
    center->setAlignment(Qt::AlignCenter);
    center->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("Tambah Server STB"), this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #0F172A;"));
    auto* sub = new QLabel(QStringLiteral("Masukkan alamat IP dan port gRPC STB"), this);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet(QStringLiteral("font-size: 13px; color: #64748B;"));

    endpointEdit_ = new QLineEdit(this);
    endpointEdit_->setFixedWidth(300);
    endpointEdit_->setFixedHeight(44);
    endpointEdit_->setAlignment(Qt::AlignCenter);
    endpointEdit_->setPlaceholderText(QStringLiteral("127.0.0.1:50051"));
    endpointEdit_->setStyleSheet(QStringLiteral(
        "QLineEdit { background: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; font-size: 15px; font-weight: 700; color: #0F172A; }"
        "QLineEdit:focus { background: #FEFCE8; border: 2px solid #0F172A; }"));
    connect(endpointEdit_, &QLineEdit::returnPressed, this, &ManualServerStep::submit);

    center->addWidget(title);
    center->addWidget(sub);
    center->addSpacing(8);
    center->addWidget(endpointEdit_, 0, Qt::AlignCenter);
    root->addLayout(center);
    root->addStretch();

    auto* saveBtn = new QPushButton(QStringLiteral("Tambahkan Server"), this);
    saveBtn->setMinimumHeight(48);
    saveBtn->setCursor(Qt::PointingHandCursor);
    saveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFE500; color: #0F172A; border: none; border-top: 2px solid #0F172A; border-radius: 0px; font-size: 14px; font-weight: 900; }"
        "QPushButton:hover { background-color: #FACC15; }"));
    connect(saveBtn, &QPushButton::clicked, this, &ManualServerStep::submit);
    root->addWidget(saveBtn);
}

void ManualServerStep::prepare(const QString& fallbackEndpoint) {
    endpointEdit_->setText(fallbackEndpoint);
    endpointEdit_->setFocus();
    endpointEdit_->selectAll();
}

void ManualServerStep::submit() {
    const QString input = endpointEdit_->text().trimmed();
    if (input.isEmpty()) return;
    const QString host = input.section(':', 0, 0);
    bool okPort = false;
    quint16 port = input.section(':', 1, 1).toUShort(&okPort);
    if (!okPort) port = 50051;
    emit serverSubmitted(host, port);
}

} // namespace printedge::ui::pages
