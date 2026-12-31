#pragma once

#include <QString>

namespace printedge::ui::theme {

inline QString appStyleSheet() {
    return QStringLiteral(R"(
        QMainWindow, QWidget#RootShell {
            background-color: #F8FAFC;
            color: #0F172A;
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
            font-size: 13px;
        }

        QToolTip {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 1px solid #CBD5E1;
            padding: 6px 10px;
            font-size: 12px;
        }

        /* Sidebar */
        QFrame#Sidebar {
            background-color: #FFFFFF;
            border-right: 1px solid #E2E8F0;
        }
        QLabel#BrandTitle {
            font-size: 18px;
            font-weight: 700;
            color: #0F172A;
            letter-spacing: 0.4px;
        }
        QLabel#BrandSub {
            font-size: 11px;
            color: #64748B;
        }
        QPushButton#NavBtn {
            text-align: left;
            padding: 0px;
            border-radius: 0px;
            border: none;
            border-left: 3px solid transparent;
            border-bottom: 1px solid #F1F5F9;
            background-color: transparent;
            color: #475569;
        }
        QPushButton#NavBtn:hover {
            background-color: #F8FAFC;
        }
        QPushButton#NavBtn:checked {
            background-color: #EFF6FF;
            border-left: 3px solid #2563EB;
        }
        QPushButton#NavBtn:disabled {
            color: #CBD5E1;
        }

        /* Page Headers */
        QLabel#PageTitle {
            font-size: 20px;
            font-weight: 700;
            color: #0F172A;
        }
        QLabel#PageSub {
            font-size: 12px;
            color: #64748B;
        }

        /* Modern Cards & Edge-to-Edge Bottom Bar */
        QFrame#Card {
            background-color: #FFFFFF;
            border: 1px solid #E2E8F0;
            border-radius: 12px;
        }
        QFrame#Card:hover {
            border: 1px solid #CBD5E1;
        }
        QFrame#TopBar {
            background-color: #FFFFFF;
            border-bottom: 1px solid #E2E8F0;
            border-radius: 0px;
        }
        QFrame#BottomBar {
            background-color: #FFFFFF;
            border-top: 1px solid #E2E8F0;
            border-radius: 0px;
        }
        QFrame#SidebarFooter {
            background-color: #FFFFFF;
            border-top: 1px solid #E2E8F0;
            border-radius: 0px;
        }
        QLabel#Avatar {
            background-color: #EFF6FF;
            color: #1D4ED8;
            border: 1px solid #BFDBFE;
            border-radius: 16px;
            font-size: 13px;
            font-weight: 700;
        }
        QLabel#CardTitle {
            font-size: 14px;
            font-weight: 600;
            color: #0F172A;
        }
        QLabel#CardMeta {
            font-size: 12px;
            color: #64748B;
        }

        /* Badges / Pills */
        QLabel#PillBlue {
            background-color: #EFF6FF;
            color: #1D4ED8;
            border: 1px solid #BFDBFE;
            border-radius: 10px;
            padding: 3px 9px;
            font-size: 11px;
            font-weight: 600;
        }
        QLabel#PillGreen {
            background-color: #ECFDF5;
            color: #047857;
            border: 1px solid #A7F3D0;
            border-radius: 10px;
            padding: 3px 9px;
            font-size: 11px;
            font-weight: 600;
        }
        QLabel#PillAmber {
            background-color: #FFFBEB;
            color: #B45309;
            border: 1px solid #FDE68A;
            border-radius: 10px;
            padding: 3px 9px;
            font-size: 11px;
            font-weight: 600;
        }
        QLabel#PillMuted {
            background-color: #F1F5F9;
            color: #64748B;
            border: 1px solid #E2E8F0;
            border-radius: 10px;
            padding: 3px 9px;
            font-size: 11px;
        }

        /* Inputs */
        QLineEdit, QSpinBox, QComboBox {
            background-color: #FFFFFF;
            border: 1px solid #CBD5E1;
            border-radius: 8px;
            padding: 8px 12px;
            color: #0F172A;
            selection-background-color: #2563EB;
            selection-color: #FFFFFF;
        }
        QLineEdit:focus, QSpinBox:focus, QComboBox:focus {
            border: 1px solid #2563EB;
        }
        QComboBox::drop-down {
            border: none;
            width: 24px;
            background: transparent;
        }
        QComboBox QAbstractItemView {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 1px solid #CBD5E1;
            selection-background-color: #EFF6FF;
            selection-color: #1D4ED8;
        }

        /* Buttons */
        QPushButton#PrimaryBtn {
            background-color: #2563EB;
            color: #FFFFFF;
            border: none;
            border-radius: 8px;
            padding: 8px 16px;
            font-weight: 600;
        }
        QPushButton#PrimaryBtn:hover {
            background-color: #1D4ED8;
        }
        QPushButton#PrimaryBtn:pressed {
            background-color: #1E40AF;
        }
        QPushButton#SecondaryBtn {
            background-color: #F1F5F9;
            color: #334155;
            border: 1px solid #E2E8F0;
            border-radius: 8px;
            padding: 8px 14px;
            font-weight: 500;
        }
        QPushButton#SecondaryBtn:hover {
            background-color: #E2E8F0;
            color: #0F172A;
        }
        QPushButton#DangerBtn {
            background-color: #FEF2F2;
            color: #DC2626;
            border: 1px solid #FECACA;
            border-radius: 8px;
            padding: 7px 14px;
            font-weight: 600;
        }
        QPushButton#IconPrimaryBtn {
            background-color: #2563EB;
            border: none;
            border-radius: 8px;
            min-width: 34px;
            max-width: 34px;
            min-height: 34px;
            max-height: 34px;
        }
        QPushButton#IconPrimaryBtn:hover {
            background-color: #1D4ED8;
        }
        QPushButton#IconBtn {
            background-color: #F1F5F9;
            border: 1px solid #E2E8F0;
            border-radius: 8px;
            min-width: 34px;
            max-width: 34px;
            min-height: 34px;
            max-height: 34px;
        }
        QPushButton#IconBtn:hover {
            background-color: #E2E8F0;
        }
        QPushButton#IconDangerBtn {
            background-color: #FEF2F2;
            border: 1px solid #FECACA;
            border-radius: 8px;
            min-width: 34px;
            max-width: 34px;
            min-height: 34px;
            max-height: 34px;
        }
        QPushButton#IconDangerBtn:hover {
            background-color: #FEE2E2;
        }

        /* ScrollArea & Tabs */
        QScrollArea {
            border: none;
            background-color: transparent;
        }
        QWidget#ScrollContent {
            background-color: transparent;
        }
        QTabWidget::pane {
            border: none;
            border-top: 1px solid #E2E8F0;
            background-color: transparent;
        }
        QTabBar::tab {
            background-color: transparent;
            color: #64748B;
            padding: 8px 16px;
            margin-right: 6px;
            border-bottom: 2px solid transparent;
            font-weight: 500;
        }
        QTabBar::tab:hover {
            color: #0F172A;
        }
        QTabBar::tab:selected {
            color: #1D4ED8;
            border-bottom: 2px solid #2563EB;
            font-weight: 600;
        }
    )");
}

} // namespace printedge::ui::theme
