#include "ThemeManager.h"
#include <QSettings>
#include <QWidget>

ThemeManager::Theme ThemeManager::currentTheme() {
    QSettings settings("AcademicERP", "FacultyWorkloadSystem");
    return settings.value("ui/darkMode", false).toBool() ? Theme::Dark : Theme::Light;
}

void ThemeManager::setTheme(Theme theme) {
    QSettings settings("AcademicERP", "FacultyWorkloadSystem");
    settings.setValue("ui/darkMode", theme == Theme::Dark);
}

void ThemeManager::applyToWidget(QWidget *widget) {
    if (widget) {
        widget->setStyleSheet(styleSheet(currentTheme()));
    }
}

QString ThemeManager::styleSheet(Theme theme) {
    if (theme == Theme::Dark) {
        return R"(
            QMainWindow, QDialog { background-color: #0B1120; color: #E2E8F0; }
            QFrame#Sidebar {
                background-color: #020617;
                border-right: 1px solid #1E293B;
            }
            QPushButton.NavBtn {
                text-align: left;
                padding: 11px 16px;
                border: none;
                border-radius: 8px;
                color: #94A3B8;
                font-size: 13px;
                font-weight: bold;
                background-color: transparent;
            }
            QPushButton.NavBtn:hover { background-color: #1E293B; color: #F8FAFC; }
            QPushButton.NavBtn:checked { background-color: #2563EB; color: #FFFFFF; }
            QFrame.Card, QGroupBox {
                background-color: #111827;
                border: 1px solid #1F2937;
                border-radius: 10px;
                font-weight: bold;
                color: #F1F5F9;
            }
            QGroupBox { margin-top: 12px; padding-top: 16px; }
            QGroupBox::title {
                subcontrol-origin: margin;
                left: 14px;
                padding: 0 6px;
                color: #E2E8F0;
                font-size: 13px;
            }
            QLabel { color: #E2E8F0; }
            QLineEdit, QComboBox, QDoubleSpinBox, QTimeEdit, QTextEdit {
                padding: 6px 9px;
                border: 1px solid #334155;
                border-radius: 6px;
                background-color: #1E293B;
                color: #F8FAFC;
                font-weight: normal;
            }
            QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus, QTimeEdit:focus, QTextEdit:focus {
                border: 1.5px solid #3B82F6;
                background-color: #0F172A;
            }
            QTableWidget {
                background-color: #111827;
                color: #E2E8F0;
                border: 1px solid #1F2937;
                border-radius: 8px;
                gridline-color: #1F2937;
                selection-background-color: #1E3A8A;
                selection-color: #FFFFFF;
            }
            QHeaderView::section {
                background-color: #1E293B;
                color: #CBD5E1;
                font-weight: bold;
                padding: 8px;
                border: none;
                border-bottom: 1.5px solid #334155;
            }
            QPushButton.PrimaryBtn {
                background-color: #2563EB; color: #FFFFFF; border: none;
                border-radius: 6px; padding: 8px 14px; font-weight: bold;
            }
            QPushButton.PrimaryBtn:hover { background-color: #1D4ED8; }
            QPushButton.SuccessBtn {
                background-color: #16A34A; color: #FFFFFF; border: none;
                border-radius: 6px; padding: 8px 14px; font-weight: bold;
            }
            QPushButton.SuccessBtn:hover { background-color: #15803D; }
            QPushButton.DangerBtn {
                background-color: #7F1D1D; color: #FECACA; border: 1px solid #991B1B;
                border-radius: 6px; padding: 7px 12px; font-weight: bold;
            }
            QPushButton.DangerBtn:hover { background-color: #991B1B; }
            QPushButton.SecondaryBtn {
                background-color: #1E293B; color: #E2E8F0; border: 1px solid #334155;
                border-radius: 6px; padding: 7px 12px; font-weight: bold;
            }
            QPushButton.SecondaryBtn:hover { background-color: #334155; }
        )";
    }

    return R"(
        QMainWindow { background-color: #F1F5F9; }
        QFrame#Sidebar {
            background-color: #0F172A;
            border-right: 1px solid #1E293B;
        }
        QPushButton.NavBtn {
            text-align: left;
            padding: 11px 16px;
            border: none;
            border-radius: 8px;
            color: #CBD5E1;
            font-size: 13px;
            font-weight: bold;
            background-color: transparent;
        }
        QPushButton.NavBtn:hover {
            background-color: #1E293B;
            color: #FFFFFF;
        }
        QPushButton.NavBtn:checked {
            background-color: #2563EB;
            color: #FFFFFF;
        }
        QFrame.Card, QGroupBox {
            background-color: #FFFFFF;
            border: 1px solid #E2E8F0;
            border-radius: 10px;
            font-weight: bold;
            color: #0F172A;
        }
        QGroupBox {
            margin-top: 12px;
            padding-top: 16px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 14px;
            padding: 0 6px;
            color: #1E293B;
            font-size: 13px;
        }
        QLineEdit, QComboBox, QDoubleSpinBox, QTimeEdit, QTextEdit {
            padding: 6px 9px;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            background-color: #F8FAFC;
            color: #0F172A;
            font-weight: normal;
        }
        QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus, QTimeEdit:focus, QTextEdit:focus {
            border: 1.5px solid #2563EB;
            background-color: #FFFFFF;
        }
        QTableWidget {
            background-color: #FFFFFF;
            border: 1px solid #E2E8F0;
            border-radius: 8px;
            gridline-color: #F1F5F9;
            selection-background-color: #DBEAFE;
            selection-color: #1E3A8A;
        }
        QHeaderView::section {
            background-color: #F8FAFC;
            color: #334155;
            font-weight: bold;
            padding: 8px;
            border: none;
            border-bottom: 1.5px solid #E2E8F0;
        }
        QPushButton.PrimaryBtn {
            background-color: #2563EB;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 8px 14px;
            font-weight: bold;
        }
        QPushButton.PrimaryBtn:hover { background-color: #1D4ED8; }
        QPushButton.SuccessBtn {
            background-color: #16A34A;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 8px 14px;
            font-weight: bold;
        }
        QPushButton.SuccessBtn:hover { background-color: #15803D; }
        QPushButton.DangerBtn {
            background-color: #FEE2E2;
            color: #B91C1C;
            border: 1px solid #FCA5A5;
            border-radius: 6px;
            padding: 7px 12px;
            font-weight: bold;
        }
        QPushButton.DangerBtn:hover { background-color: #FECACA; }
        QPushButton.SecondaryBtn {
            background-color: #F1F5F9;
            color: #1E293B;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 7px 12px;
            font-weight: bold;
        }
        QPushButton.SecondaryBtn:hover { background-color: #E2E8F0; }
    )";
}
