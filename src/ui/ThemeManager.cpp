#include "ThemeManager.h"

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QWidget>

void ThemeManager::applyToApplication(QApplication &app) {
    QFont font("Segoe UI");
    font.setStyleHint(QFont::SansSerif);
    font.setPointSize(9);
    app.setFont(font);

    QPalette pal;
    pal.setColor(QPalette::Window, QColor("#F0F0F0"));
    pal.setColor(QPalette::WindowText, QColor("#1E293B"));
    pal.setColor(QPalette::Base, QColor("#FFFFFF"));
    pal.setColor(QPalette::AlternateBase, QColor("#F8FAFC"));
    pal.setColor(QPalette::ToolTipBase, QColor("#FFFFFF"));
    pal.setColor(QPalette::ToolTipText, QColor("#1E293B"));
    pal.setColor(QPalette::Text, QColor("#1E293B"));
    pal.setColor(QPalette::Button, QColor("#E2E8F0"));
    pal.setColor(QPalette::ButtonText, QColor("#1E293B"));
    pal.setColor(QPalette::BrightText, QColor("#FFFFFF"));
    pal.setColor(QPalette::Highlight, QColor("#2563EB"));
    pal.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    pal.setColor(QPalette::PlaceholderText, QColor("#64748B"));
    pal.setColor(QPalette::Mid, QColor("#CBD5E1"));
    pal.setColor(QPalette::Dark, QColor("#94A3B8"));
    pal.setColor(QPalette::Light, QColor("#FFFFFF"));
    app.setPalette(pal);

    app.setStyleSheet(styleSheet());
}

void ThemeManager::applyToWidget(QWidget *widget) {
    if (widget) {
        widget->setStyleSheet(styleSheet());
    }
}

QString ThemeManager::styleSheet() {
    return R"(
        * {
            font-family: "Segoe UI", "Inter", "Ubuntu", sans-serif;
        }
        QMainWindow, QDialog {
            background-color: #F0F0F0;
            color: #1E293B;
        }
        QWidget {
            color: #1E293B;
        }
        QStackedWidget, QStackedWidget > QWidget {
            background-color: #F0F0F0;
        }

        /* Top Utility Bar */
        QFrame#TopBar {
            background-color: #F0F0F0;
            border-bottom: 1px solid #CBD5E1;
        }

        /* Collapsible Left Sidebar */
        QFrame#Sidebar {
            background-color: #EAEAEA;
            border-right: 1px solid #CBD5E1;
        }
        QPushButton.NavBtn {
            text-align: left;
            padding: 8px 12px;
            border: none;
            border-radius: 4px;
            color: #1E293B;
            font-size: 12px;
            font-weight: 500;
            background-color: transparent;
        }
        QPushButton.NavBtn:hover {
            background-color: #E2E8F0;
        }
        QPushButton.NavBtn:checked {
            background-color: #DBEAFE;
            color: #1D4ED8;
            font-weight: 600;
        }

        /* Classic GroupBoxes & Panels */
        QFrame.Card {
            background-color: #FFFFFF;
            border: 1px solid #CBD5E1;
            border-radius: 4px;
            color: #1E293B;
        }
        QGroupBox {
            background-color: #F8FAFC;
            border: 1px solid #CBD5E1;
            border-radius: 4px;
            margin-top: 10px;
            padding: 14px 10px 10px 10px;
            font-size: 12px;
            font-weight: 600;
            color: #1E293B;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px;
            background-color: #F0F0F0;
            color: #1E293B;
            font-size: 12px;
            font-weight: 600;
        }

        /* Typography */
        QLabel {
            color: #1E293B;
            background-color: transparent;
        }
        QLabel.MutedLabel {
            color: #475569;
            font-size: 12px;
        }
        QLabel.StatusLine {
            background-color: #FFFFFF;
            border: 1px solid #CBD5E1;
            border-radius: 4px;
            padding: 6px 10px;
            color: #1E293B;
            font-size: 12px;
            font-weight: 600;
        }

        /* Crisp White Inputs */
        QLineEdit, QComboBox, QDoubleSpinBox, QSpinBox, QTimeEdit, QTextEdit {
            padding: 5px 8px;
            border: 1px solid #CBD5E1;
            border-radius: 4px;
            background-color: #FFFFFF;
            color: #1E293B;
            font-size: 12px;
            font-weight: normal;
            min-height: 24px;
            selection-background-color: #DBEAFE;
            selection-color: #1D4ED8;
        }
        QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus, QSpinBox:focus, QTimeEdit:focus, QTextEdit:focus {
            border: 1px solid #2563EB;
            background-color: #FFFFFF;
        }
        QLineEdit:disabled, QComboBox:disabled {
            background-color: #E2E8F0;
            color: #64748B;
        }
        QComboBox QAbstractItemView {
            background-color: #FFFFFF;
            color: #1E293B;
            border: 1px solid #CBD5E1;
            selection-background-color: #DBEAFE;
            selection-color: #1D4ED8;
        }

        /* Native-Style Folder Tabs */
        QTabWidget::pane {
            border: 1px solid #CBD5E1;
            background-color: #FFFFFF;
            top: -1px;
            padding: 6px;
        }
        QTabBar {
            background-color: transparent;
        }
        QTabBar::tab {
            background-color: #E2E8F0;
            color: #334155;
            border: 1px solid #CBD5E1;
            border-bottom: none;
            border-top-left-radius: 4px;
            border-top-right-radius: 4px;
            padding: 6px 14px;
            margin-right: 2px;
            font-size: 12px;
            font-weight: 500;
        }
        QTabBar::tab:hover {
            background-color: #F8FAFC;
            color: #1E293B;
        }
        QTabBar::tab:selected {
            background-color: #FFFFFF;
            color: #1D4ED8;
            font-weight: 600;
            padding-bottom: 7px;
        }

        /* Crisp White Data Tables */
        QTableWidget {
            background-color: #FFFFFF;
            color: #1E293B;
            border: 1px solid #CBD5E1;
            gridline-color: #E2E8F0;
            selection-background-color: #DBEAFE;
            selection-color: #1E3A8A;
            alternate-background-color: #F8FAFC;
        }
        QTableWidget::item {
            padding: 4px 8px;
        }
        QHeaderView::section {
            background-color: #F0F0F0;
            color: #334155;
            font-size: 11px;
            font-weight: 600;
            padding: 6px 8px;
            border: none;
            border-bottom: 1px solid #CBD5E1;
            border-right: 1px solid #E2E8F0;
        }

        /* Minimal Color System Buttons */
        QPushButton.PrimaryBtn {
            background-color: #2563EB;
            color: #FFFFFF;
            border: 1px solid #1D4ED8;
            border-radius: 4px;
            padding: 6px 12px;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton.PrimaryBtn:hover {
            background-color: #1D4ED8;
        }
        QPushButton.SuccessBtn {
            background-color: #2E7D32;
            color: #FFFFFF;
            border: 1px solid #1B5E20;
            border-radius: 4px;
            padding: 6px 12px;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton.SuccessBtn:hover {
            background-color: #1B5E20;
        }
        QPushButton.SecondaryBtn {
            background-color: #E2E8F0;
            color: #1E293B;
            border: 1px solid #CBD5E1;
            border-radius: 4px;
            padding: 5px 10px;
            font-size: 12px;
            font-weight: 500;
        }
        QPushButton.SecondaryBtn:hover {
            background-color: #CBD5E1;
        }
        QPushButton.DangerBtn {
            background-color: #E2E8F0;
            color: #B91C1C;
            border: 1px solid #CBD5E1;
            border-radius: 4px;
            padding: 5px 10px;
            font-size: 12px;
            font-weight: 500;
        }
        QPushButton.DangerBtn:hover {
            background-color: #FEE2E2;
            border-color: #FCA5A5;
        }

        QMenu {
            background-color: #FFFFFF;
            color: #1E293B;
            border: 1px solid #CBD5E1;
        }
        QMenu::item {
            padding: 5px 16px;
        }
        QMenu::item:selected {
            background-color: #DBEAFE;
            color: #1D4ED8;
        }
        QCheckBox {
            color: #1E293B;
            spacing: 6px;
        }
    )";
}
