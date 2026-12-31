#pragma once

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVector>

#include "app/ui/theme/icons.hpp"

namespace printedge::ui::components {

class SidebarWidget : public QFrame {
    Q_OBJECT

public:
    explicit SidebarWidget(QWidget* parent = nullptr);

    void setCompact(bool compact);
    void setActiveNav(int index);
    void clearSelection();

signals:
    void navSelected(int index);

private:
    struct NavItemRef {
        QHBoxLayout* row = nullptr;
        QLabel* ico = nullptr;
        theme::IconKind kind;
    };

    QLabel* brandTitle_ = nullptr;
    QLabel* brandSub_ = nullptr;
    QButtonGroup* navGroup_ = nullptr;
    QPushButton* navPrinters_ = nullptr;
    QPushButton* navConfig_ = nullptr;
    QPushButton* navAccounts_ = nullptr;
    QVector<QWidget*> textWidgets_;
    QVector<NavItemRef> navItems_;
};

} // namespace printedge::ui::components
