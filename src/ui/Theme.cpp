#include "Theme.h"

namespace General::Theme {

QString styleSheet(Mode mode) {
    if (mode == Mode::Dark) {
        return QStringLiteral(R"(
            * {
                font-family: "Segoe UI", "Inter", sans-serif;
                font-size: 9.5pt;
            }
            QMainWindow, QDialog, QWidget {
                background-color: #141922;
                color: #e4eaf3;
            }
            QMenuBar {
                background-color: #10141c;
                color: #dce4f0;
                border-bottom: 1px solid #263042;
                padding: 2px;
            }
            QMenuBar::item {
                padding: 4px 10px;
                border-radius: 4px;
            }
            QMenuBar::item:selected {
                background-color: #263349;
            }
            QMenu {
                background-color: #1b2230;
                border: 1px solid #303d54;
                padding: 4px;
            }
            QMenu::item {
                padding: 6px 24px 6px 12px;
                border-radius: 4px;
            }
            QMenu::item:selected {
                background-color: #2b4e7c;
            }
            QFrame#kpiBar {
                background-color: #1a212e;
                border-bottom: 1px solid #2a3448;
            }
            QFrame#kpiCard {
                background-color: #111620;
                border: 1px solid #273146;
                border-radius: 6px;
            }
            QLabel#kpiTitle {
                color: #8b9bb5;
                font-size: 7.5pt;
                font-weight: 600;
            }
            QLabel#kpiValue {
                color: #f0f5fc;
                font-size: 12pt;
                font-weight: 700;
            }
            QLabel#sectionTitle {
                color: #f0f5fc;
                font-size: 11pt;
                font-weight: 700;
            }
            QLabel#muted {
                color: #8e9eb8;
                font-size: 8.5pt;
            }
            QLabel#warningBanner {
                background-color: #3a1f24;
                border: 1px solid #b84b58;
                border-radius: 5px;
                color: #ffccd2;
                padding: 6px 10px;
                font-weight: 600;
            }
            QLabel#okBanner {
                background-color: #173228;
                border: 1px solid #3a8b67;
                border-radius: 5px;
                color: #b7f2d6;
                padding: 6px 10px;
                font-weight: 600;
            }
            QGroupBox {
                background-color: #1a212e;
                border: 1px solid #2a3448;
                border-radius: 8px;
                margin-top: 10px;
                padding: 12px 10px 10px 10px;
                font-weight: 600;
                color: #cdd8ea;
            }
            QGroupBox::title {
                subcontrol-origin: margin;
                left: 12px;
                padding: 0 5px;
                color: #9cb3d6;
            }
            QPushButton {
                background-color: #253147;
                color: #e8eef7;
                border: 1px solid #364765;
                border-radius: 6px;
                padding: 6px 12px;
                font-weight: 600;
            }
            QPushButton:hover {
                background-color: #30415e;
                border-color: #4b6590;
            }
            QPushButton:pressed {
                background-color: #1d283b;
            }
            QPushButton:disabled {
                background-color: #1a202c;
                color: #5d6b82;
                border-color: #252e3f;
            }
            QPushButton#primaryButton {
                background-color: #2d7d57;
                border: 1px solid #41a877;
                color: #ffffff;
                padding: 8px 20px;
                font-size: 10pt;
                font-weight: 700;
            }
            QPushButton#primaryButton:hover {
                background-color: #359467;
            }
            QPushButton#primaryButton:pressed {
                background-color: #236546;
            }
            QPushButton#accentButton {
                background-color: #2b5f9e;
                border: 1px solid #4382cf;
                color: #ffffff;
            }
            QPushButton#accentButton:hover {
                background-color: #3570b8;
            }
            QPushButton#dangerButton {
                background-color: #7d2f3a;
                border: 1px solid #b54a5a;
                color: #ffffff;
            }
            QPushButton#dangerButton:hover {
                background-color: #993947;
            }
            QTabWidget::pane {
                border: 1px solid #2a3448;
                border-radius: 6px;
                background-color: #141922;
                top: -1px;
            }
            QTabBar::tab {
                background-color: #1a212e;
                color: #9ab0cf;
                border: 1px solid #2a3448;
                border-bottom: none;
                padding: 7px 14px;
                margin-right: 3px;
                border-top-left-radius: 6px;
                border-top-right-radius: 6px;
                font-weight: 600;
            }
            QTabBar::tab:selected {
                background-color: #26334a;
                color: #ffffff;
                border-color: #416091;
            }
            QTabBar::tab:hover:!selected {
                background-color: #20293a;
                color: #d6e2f5;
            }
            QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {
                background-color: #10151e;
                border: 1px solid #303d54;
                border-radius: 5px;
                padding: 4px 8px;
                color: #eef3fa;
            }
            QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
                border-color: #4d8fd6;
            }
            QComboBox::drop-down {
                border: none;
                width: 22px;
            }
            QComboBox QAbstractItemView {
                background-color: #1a212e;
                border: 1px solid #364765;
                selection-background-color: #2b5f9e;
            }
            QSlider::groove:horizontal {
                height: 6px;
                background: #273247;
                border-radius: 3px;
            }
            QSlider::sub-page:horizontal {
                background: #3d84cf;
                border-radius: 3px;
            }
            QSlider::handle:horizontal {
                width: 14px;
                margin: -4px 0;
                border-radius: 7px;
                background: #dbe8f8;
                border: 1px solid #4170a8;
            }
            QProgressBar {
                background-color: #10151e;
                border: 1px solid #2b364b;
                border-radius: 4px;
                text-align: center;
                color: #e6eef9;
                font-size: 8pt;
                height: 16px;
            }
            QProgressBar::chunk {
                background-color: #3a8b67;
                border-radius: 3px;
            }
            QTableWidget, QListWidget, QTextEdit {
                background-color: #121720;
                alternate-background-color: #171e29;
                border: 1px solid #2a3448;
                border-radius: 6px;
                gridline-color: #232d40;
                color: #e4eaf3;
            }
            QHeaderView::section {
                background-color: #1c2433;
                color: #a9bbd6;
                border: none;
                border-right: 1px solid #2a3448;
                border-bottom: 1px solid #2a3448;
                padding: 5px 8px;
                font-weight: 600;
            }
            QTableWidget::item:selected {
                background-color: #2a4c78;
                color: #ffffff;
            }
            QStatusBar {
                background-color: #10141c;
                color: #8f9fb8;
                border-top: 1px solid #263042;
            }
            QScrollBar:vertical {
                background: #141922;
                width: 10px;
                border-radius: 5px;
            }
            QScrollBar::handle:vertical {
                background: #303e57;
                border-radius: 5px;
                min-height: 24px;
            }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
                height: 0px;
            }
        )");
    }

    // Modern Crisp Light Theme
    return QStringLiteral(R"(
        * {
            font-family: "Segoe UI", "Inter", sans-serif;
            font-size: 9.5pt;
        }
        QMainWindow, QDialog, QWidget {
            background-color: #f3f5f9;
            color: #1e2736;
        }
        QFrame#kpiBar {
            background-color: #ffffff;
            border-bottom: 1px solid #d5dce6;
        }
        QFrame#kpiCard {
            background-color: #f7f9fc;
            border: 1px solid #dce2ec;
            border-radius: 6px;
        }
        QLabel#kpiTitle {
            color: #5c6b82;
            font-size: 7.5pt;
            font-weight: 600;
        }
        QLabel#kpiValue {
            color: #121b2b;
            font-size: 12pt;
            font-weight: 700;
        }
        QLabel#sectionTitle {
            color: #162033;
            font-size: 11pt;
            font-weight: 700;
        }
        QLabel#muted {
            color: #5b687d;
            font-size: 8.5pt;
        }
        QLabel#warningBanner {
            background-color: #fdecef;
            border: 1px solid #d45d6d;
            border-radius: 5px;
            color: #7d1d2b;
            padding: 6px 10px;
            font-weight: 600;
        }
        QLabel#okBanner {
            background-color: #e7f6ef;
            border: 1px solid #3c9b71;
            border-radius: 5px;
            color: #15573c;
            padding: 6px 10px;
            font-weight: 600;
        }
        QGroupBox {
            background-color: #ffffff;
            border: 1px solid #d5dce6;
            border-radius: 8px;
            margin-top: 10px;
            padding: 12px 10px 10px 10px;
            font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 5px;
            color: #344a6b;
        }
        QPushButton {
            background-color: #e7ecf3;
            color: #1c283b;
            border: 1px solid #c3cedf;
            border-radius: 6px;
            padding: 6px 12px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #dce4f0;
        }
        QPushButton#primaryButton {
            background-color: #247851;
            border: 1px solid #1d6443;
            color: #ffffff;
            padding: 8px 20px;
            font-size: 10pt;
            font-weight: 700;
        }
        QPushButton#primaryButton:hover {
            background-color: #2b8f61;
        }
        QPushButton#accentButton {
            background-color: #2563ad;
            border: 1px solid #1e5291;
            color: #ffffff;
        }
        QPushButton#dangerButton {
            background-color: #b53a4a;
            border: 1px solid #962e3c;
            color: #ffffff;
        }
        QTabWidget::pane {
            border: 1px solid #d5dce6;
            border-radius: 6px;
            background-color: #f3f5f9;
        }
        QTabBar::tab {
            background-color: #e6ebf2;
            color: #465770;
            border: 1px solid #d5dce6;
            border-bottom: none;
            padding: 7px 14px;
            margin-right: 3px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #ffffff;
            color: #152236;
        }
        QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {
            background-color: #ffffff;
            border: 1px solid #c3cedf;
            border-radius: 5px;
            padding: 4px 8px;
        }
        QTableWidget, QListWidget, QTextEdit {
            background-color: #ffffff;
            alternate-background-color: #f5f7fb;
            border: 1px solid #d5dce6;
            border-radius: 6px;
            gridline-color: #e3e8f0;
        }
        QHeaderView::section {
            background-color: #edf1f7;
            color: #364761;
            border: none;
            border-right: 1px solid #d5dce6;
            border-bottom: 1px solid #d5dce6;
            padding: 5px 8px;
            font-weight: 600;
        }
    )");
}

QColor mapOceanColor(Mode mode) {
    return (mode == Mode::Dark) ? QColor(18, 28, 44) : QColor(178, 206, 232);
}

QColor mapBorderColor(Mode mode) {
    return (mode == Mode::Dark) ? QColor(12, 16, 24) : QColor(42, 54, 72);
}

QColor chartBackground(Mode mode) {
    return (mode == Mode::Dark) ? QColor(16, 21, 30) : QColor(255, 255, 255);
}

QColor chartGridColor(Mode mode) {
    return (mode == Mode::Dark) ? QColor(38, 48, 66) : QColor(220, 226, 235);
}

QColor chartTextColor(Mode mode) {
    return (mode == Mode::Dark) ? QColor(196, 209, 228) : QColor(44, 56, 74);
}

} // namespace General::Theme
