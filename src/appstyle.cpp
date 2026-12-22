#include "appstyle.h"

#include <QApplication>
#include <QColor>
#include <QPalette>

void configureApplicationStyle(QApplication &app) {
    app.setStyle("Fusion");

    QPalette palette = app.palette();
    palette.setColor(QPalette::Window, QColor("#EEEFEA"));
    palette.setColor(QPalette::WindowText, QColor("#26332D"));
    palette.setColor(QPalette::Base, QColor("#FFFFFF"));
    palette.setColor(QPalette::AlternateBase, QColor("#F1F2ED"));
    palette.setColor(QPalette::Text, QColor("#26332D"));
    palette.setColor(QPalette::Button, QColor("#E4E7E0"));
    palette.setColor(QPalette::ButtonText, QColor("#26332D"));
    palette.setColor(QPalette::Highlight, QColor("#456B56"));
    palette.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    app.setPalette(palette);

    app.setStyleSheet(R"QSS(
        QWidget { font-family: "Segoe UI", "Noto Sans", sans-serif; font-size: 10pt; color: #26332D; }
        QToolTip { background: #26332D; color: #FFFFFF; border: 1px solid #26332D; padding: 5px 8px; }
        QLineEdit, QComboBox, QDateEdit, QSpinBox, QDoubleSpinBox, QPlainTextEdit, QTextEdit {
            background: #FFFFFF; color: #26332D; border: 1px solid #BFC7BD;
            border-radius: 1px; padding: 5px 7px; selection-background-color: #456B56;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus,
        QPlainTextEdit:focus, QTextEdit:focus { border: 1px solid #456B56; }
        QComboBox::drop-down, QDateEdit::drop-down { border: none; width: 22px; }
        QPushButton { background: #E4E7E0; color: #26332D; border: 1px solid #BFC7BD;
            border-radius: 1px; padding: 5px 11px; min-height: 18px; }
        QPushButton:hover { background: #D9DED6; border-color: #98A497; }
        QPushButton:pressed { background: #CDD5CB; }
        QPushButton:disabled { color: #929B92; background: #E9EBE6; }
        QTableWidget, QTableView, QTreeWidget, QListWidget {
            background: #FFFFFF; alternate-background-color: #F4F4F0;
            color: #26332D; gridline-color: #D2D7D0; border: 1px solid #C9CEC7;
            selection-background-color: #E2E7E0; selection-color: #26332D;
        }
        QHeaderView::section { background: #E4E7E0; color: #344238; border: none;
            border-right: 1px solid #C9CEC7; border-bottom: 1px solid #BFC7BD;
            padding: 6px 8px; font-weight: 600; }
        QProgressBar { background: #E1E4DE; border: 1px solid #C9CEC7; border-radius: 1px;
            text-align: center; color: #26332D; min-height: 10px; }
        QScrollBar:vertical { background: #EEEFEA; width: 11px; margin: 2px; }
        QScrollBar::handle:vertical { background: #B8C0B6; min-height: 24px; border-radius: 1px; }
        QScrollBar::handle:vertical:hover { background: #8E9B8D; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar:horizontal { background: #EEEFEA; height: 11px; margin: 2px; }
        QScrollBar::handle:horizontal { background: #B8C0B6; min-width: 24px; border-radius: 1px; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
        QTabWidget::pane { border: 1px solid #C9CEC7; background: #FFFFFF; }
        QTabBar::tab { background: #E4E7E0; border: 1px solid #C9CEC7; padding: 7px 14px; }
        QTabBar::tab:selected { background: #FFFFFF; border-bottom-color: #FFFFFF; }
    )QSS");
}
