#include "app/ui/components/footer/widget.hpp"

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QUrl>

namespace printedge::ui::components {

FooterWidget::FooterWidget(QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("AppFooter"));
    setFixedHeight(44);
    setStyleSheet(QStringLiteral(
        "QFrame#AppFooter { background-color: #FFFFFF; border: none; border-top: 1px solid #E2E8F0; border-radius: 0px; }"));

    auto* footLay = new QHBoxLayout(this);
    footLay->setContentsMargins(24, 0, 24, 0);
    footLay->setSpacing(12);

    auto* verLbl = new QLabel(QStringLiteral("PrintEdge v0.1.0"), this);
    verLbl->setStyleSheet(QStringLiteral(
        "background: transparent; border: none; color: #64748B; font-size: 12px; font-weight: 500;"));

    auto* authorBtn = new QPushButton(QStringLiteral("By Yovangga Anandhika"), this);
    authorBtn->setCursor(Qt::PointingHandCursor);
    authorBtn->setToolTip(QStringLiteral("https://github.com/YovanggaAnandhika"));
    authorBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; color: #475569; font-size: 12px; font-weight: 600; padding: 4px 0px; }"
        "QPushButton:hover { color: #2563EB; }"));
    connect(authorBtn, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/YovanggaAnandhika")));
    });

    footLay->addWidget(verLbl);
    footLay->addStretch();
    footLay->addWidget(authorBtn);
}

} // namespace printedge::ui::components
