#include "MainWindow.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication application(argc, argv);
    application.setStyle("Fusion");
    application.setStyleSheet(
        "QMainWindow, QWidget { background: #f7f9fb; color: #202b36; font-family: 'Segoe UI'; font-size: 13px; }"
        "QTabWidget::pane { border: 1px solid #e1e7ec; background: white; border-radius: 8px; }"
        "QTabBar::tab { background: #eaf0f2; padding: 11px 20px; margin-right: 3px; border-top-left-radius: 6px; border-top-right-radius: 6px; }"
        "QTabBar::tab:selected { background: #176b55; color: white; }"
        "QPushButton { background: #176b55; color: white; border: none; border-radius: 6px; padding: 9px 15px; }"
        "QPushButton:hover { background: #125641; }"
        "QTableWidget { background: white; border: 1px solid #e1e7ec; gridline-color: #edf0f2; selection-background-color: #d7eee5; selection-color: #202b36; }"
        "QHeaderView::section { background: #edf3f1; padding: 8px; border: none; font-weight: 600; }"
        "QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit { background: white; border: 1px solid #ccd6d3; border-radius: 5px; padding: 6px; }"
    );

    MainWindow window;
    window.show();
    return application.exec();
}
