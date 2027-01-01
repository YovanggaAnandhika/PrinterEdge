#pragma once

#include <QString>

namespace printedge::ui::theme {

inline QString appStyleSheet() {
    return QStringLiteral(R"(
        QMainWindow, QWidget#RootShell {
            background-color: #FFFFFF;
            color: #0F172A;
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
            font-size: 13px;
        }

        QToolTip {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 2px solid #0F172A;
            padding: 6px 10px;
            font-size: 12px;
            font-weight: 700;
        }

        /* Sidebar (Brutalist) */
        QFrame#Sidebar {
            background-color: #FFFFFF;
            border-right: 2px solid #0F172A;
        }
        QLabel#BrandTitle {
            font-size: 18px;
            font-weight: 900;
            color: #0F172A;
            letter-spacing: 0.6px;
        }
        QLabel#BrandSub {
            font-size: 11px;
            font-weight: 700;
            color: #475569;
        }
        QPushButton#NavBtn {
            text-align: left;
            padding: 0px;
            border-radius: 0px;
            border: none;
            border-left: 6px solid transparent;
            border-bottom: 2px solid #0F172A;
            background-color: #FFFFFF;
            color: #0F172A;
        }
        QPushButton#NavBtn:hover {
            background-color: #FEF9C3;
        }
        QPushButton#NavBtn:checked {
            background-color: #FFE500;
            border-left: 6px solid #0F172A;
        }
        QPushButton#NavBtn:disabled {
            color: #94A3B8;
        }

        /* Page Headers */
        QLabel#PageTitle {
            font-size: 22px;
            font-weight: 900;
            color: #0F172A;
            letter-spacing: -0.3px;
        }
        QLabel#PageSub {
            font-size: 12px;
            font-weight: 600;
            color: #475569;
        }

        /* Structural Bars */
        QFrame#TopBar {
            background-color: #F5F5F0;
            border-bottom: 2px solid #0F172A;
            border-radius: 0px;
        }
        QFrame#BottomBar {
            background-color: #F5F5F0;
            border-top: 2px solid #0F172A;
            border-radius: 0px;
        }
        QLabel#Avatar {
            background-color: #FFE500;
            color: #0F172A;
            border: 2px solid #0F172A;
            border-radius: 0px;
            font-size: 13px;
            font-weight: 900;
        }
        QLabel#CardTitle {
            font-size: 14px;
            font-weight: 800;
            color: #0F172A;
        }
        QLabel#CardMeta {
            font-size: 12px;
            font-weight: 500;
            color: #475569;
        }

        /* Inputs */
        QLineEdit, QSpinBox, QComboBox {
            background-color: #FFFFFF;
            border: 2px solid #0F172A;
            border-radius: 0px;
            padding: 8px 12px;
            color: #0F172A;
            font-weight: 600;
            selection-background-color: #FFE500;
            selection-color: #0F172A;
        }
        QLineEdit:focus, QSpinBox:focus, QComboBox:focus {
            background-color: #FEFCE8;
            border: 2px solid #0F172A;
        }
        QComboBox::drop-down {
            border: none;
            width: 24px;
            background: transparent;
        }
        QComboBox QAbstractItemView {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 2px solid #0F172A;
            selection-background-color: #FFE500;
            selection-color: #0F172A;
        }

        /* Brutalist Buttons */
        QPushButton#PrimaryBtn {
            background-color: #FFE500;
            color: #0F172A;
            border: 2px solid #0F172A;
            border-radius: 0px;
            padding: 8px 16px;
            font-weight: 800;
        }
        QPushButton#PrimaryBtn:hover {
            background-color: #FACC15;
        }
        QPushButton#PrimaryBtn:pressed {
            background-color: #EAB308;
        }
        QPushButton#SecondaryBtn {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 2px solid #0F172A;
            border-radius: 0px;
            padding: 7px 14px;
            font-weight: 700;
        }
        QPushButton#SecondaryBtn:hover {
            background-color: #FFE500;
        }
        QPushButton#DangerBtn {
            background-color: #FEE2E2;
            color: #991B1B;
            border: 2px solid #0F172A;
            border-radius: 0px;
            padding: 7px 14px;
            font-weight: 800;
        }
        QPushButton#IconPrimaryBtn {
            background-color: #2563EB;
            border: 2px solid #0F172A;
            border-radius: 0px;
            min-width: 34px;
            max-width: 34px;
            min-height: 34px;
            max-height: 34px;
        }
        QPushButton#IconPrimaryBtn:hover {
            background-color: #1D4ED8;
        }
        QPushButton#IconBtn {
            background-color: #FFFFFF;
            border: 2px solid #0F172A;
            border-radius: 0px;
            min-width: 34px;
            max-width: 34px;
            min-height: 34px;
            max-height: 34px;
        }
        QPushButton#IconBtn:hover {
            background-color: #FFE500;
        }
        QPushButton#IconDangerBtn {
            background-color: #FEE2E2;
            border: 2px solid #0F172A;
            border-radius: 0px;
            min-width: 34px;
            max-width: 34px;
            min-height: 34px;
            max-height: 34px;
        }
        QPushButton#IconDangerBtn:hover {
            background-color: #FECACA;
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
            border-top: 2px solid #0F172A;
            background-color: transparent;
        }
        QTabBar::tab {
            background-color: #F5F5F0;
            color: #475569;
            padding: 10px 18px;
            margin-right: 0px;
            border-right: 2px solid #0F172A;
            border-top: 2px solid #0F172A;
            font-weight: 700;
        }
        QTabBar::tab:hover {
            background-color: #FEF9C3;
            color: #0F172A;
        }
        QTabBar::tab:selected {
            background-color: #FFE500;
            color: #0F172A;
            font-weight: 900;
        }
    )");
}

} // namespace printedge::ui::theme
