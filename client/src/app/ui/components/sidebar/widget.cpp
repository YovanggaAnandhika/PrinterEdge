#include "app/ui/components/sidebar/widget.hpp"

#include <QVBoxLayout>

namespace printedge::ui::components {

SidebarWidget::SidebarWidget(QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("Sidebar"));
    setMinimumWidth(64);
    setMaximumWidth(260);

    auto* sideLay = new QVBoxLayout(this);
    sideLay->setContentsMargins(0, 0, 0, 0);
    sideLay->setSpacing(0);

    auto* brandBox = new QFrame(this);
    brandBox->setObjectName(QStringLiteral("BrandBox"));
    brandBox->setFixedHeight(64);
    brandBox->setStyleSheet(QStringLiteral(
        "QFrame#BrandBox { border: none; border-bottom: 2px solid #0F172A; background: #FFFFFF; }"));
    auto* brandLay = new QVBoxLayout(brandBox);
    brandLay->setContentsMargins(16, 0, 16, 0);
    brandLay->setAlignment(Qt::AlignVCenter);
    brandLay->setSpacing(2);

    brandTitle_ = new QLabel(QStringLiteral("Printer Edge"), brandBox);
    brandTitle_->setObjectName(QStringLiteral("BrandTitle"));
    brandSub_ = new QLabel(QStringLiteral("Print Server"), brandBox);
    brandSub_->setObjectName(QStringLiteral("BrandSub"));
    brandLay->addWidget(brandTitle_);
    brandLay->addWidget(brandSub_);
    sideLay->addWidget(brandBox);

    navGroup_ = new QButtonGroup(this);
    navGroup_->setExclusive(true);

    auto addGroupTitle = [&](const QString& text) {
        auto* lbl = new QLabel(text.toUpper(), this);
        lbl->setStyleSheet(QStringLiteral(
            "font-size: 10px; font-weight: 800; color: #0F172A; letter-spacing: 0.8px; "
            "background-color: #F5F5F0; padding: 10px 18px 8px 18px; border-bottom: 2px solid #0F172A;"));
        sideLay->addWidget(lbl);
        textWidgets_.append(lbl);
    };

    auto addNav = [&](const QString& title, const QString& subtitle, theme::IconKind kind, int idx) {
        auto* btn = new QPushButton(this);
        btn->setObjectName(QStringLiteral("NavBtn"));
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(54);
        btn->setToolTip(title);

        auto* row = new QHBoxLayout(btn);
        row->setContentsMargins(16, 10, 14, 10);
        row->setSpacing(12);

        auto* ico = new QLabel(btn);
        ico->setAttribute(Qt::WA_TransparentForMouseEvents);
        ico->setAlignment(Qt::AlignCenter);
        ico->setPixmap(theme::makeIcon(kind, QColor(QStringLiteral("#475569"))).pixmap(18, 18));

        auto* textCol = new QVBoxLayout();
        textCol->setSpacing(2);
        auto* titleLbl = new QLabel(title.toUpper(), btn);
        titleLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        titleLbl->setStyleSheet(QStringLiteral(
            "font-size: 12px; font-weight: 700; color: #0F172A; letter-spacing: 0.5px;"));
        auto* subLbl = new QLabel(subtitle, btn);
        subLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        subLbl->setStyleSheet(QStringLiteral("font-size: 11px; color: #64748B;"));

        textCol->addWidget(titleLbl);
        textCol->addWidget(subLbl);

        row->addWidget(ico);
        row->addLayout(textCol, 1);

        textWidgets_.append(titleLbl);
        textWidgets_.append(subLbl);
        navItems_.append(NavItemRef{row, ico, kind});

        navGroup_->addButton(btn, idx);
        sideLay->addWidget(btn);
        return btn;
    };

    addGroupTitle(QStringLiteral("UTAMA"));
    navPrinters_ = addNav(QStringLiteral("PRINTER"), QStringLiteral("Perangkat & Antrian"), theme::IconKind::Printer, 0);

    addGroupTitle(QStringLiteral("PENGATURAN"));
    navConfig_ = addNav(QStringLiteral("KONFIGURASI"), QStringLiteral("Server & Database"), theme::IconKind::Config, 1);
    navAccounts_ = addNav(QStringLiteral("AKUN"), QStringLiteral("Manajemen Pengguna"), theme::IconKind::Key, 2);

    navPrinters_->setChecked(true);
    sideLay->addStretch();

    connect(navGroup_, &QButtonGroup::idClicked, this, &SidebarWidget::navSelected);
}

void SidebarWidget::setCompact(bool compact) {
    brandTitle_->setText(compact ? QStringLiteral("PE") : QStringLiteral("Printer Edge"));
    brandTitle_->setAlignment(compact ? Qt::AlignCenter : Qt::AlignLeft);
    brandSub_->setVisible(!compact);
    for (QWidget* w : textWidgets_) {
        w->setVisible(!compact);
    }
    for (const auto& item : navItems_) {
        item.row->setContentsMargins(compact ? 0 : 16, 10, compact ? 0 : 14, 10);
        item.row->setSpacing(compact ? 0 : 12);
        item.row->setStretch(0, compact ? 1 : 0);
        item.row->setStretch(1, compact ? 0 : 1);
        const int sz = compact ? 24 : 18;
        item.ico->setPixmap(theme::makeIcon(item.kind, QColor(QStringLiteral("#475569"))).pixmap(sz, sz));
    }
}

void SidebarWidget::setActiveNav(int index) {
    if (auto* btn = navGroup_->button(index)) {
        btn->setChecked(true);
    }
}

void SidebarWidget::clearSelection() {
    navGroup_->setExclusive(false);
    for (auto* btn : navGroup_->buttons()) {
        btn->setChecked(false);
    }
    navGroup_->setExclusive(true);
}

} // namespace printedge::ui::components
