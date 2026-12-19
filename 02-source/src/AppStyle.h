#pragma once
#include <QApplication>
#include <QPalette>
#include <QColor>
#include <QStyleFactory>
#include <QTableWidget>
#include <QHeaderView>

// Единая светлая палитра, независимо от системной темы Linux.
// задаёт стиль Fusion, палитру и оформление элементов управления
inline void applyAppStyle(QApplication& app) {
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#f3f1ec"));
    palette.setColor(QPalette::WindowText, QColor("#263b39"));
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::AlternateBase, QColor("#f5f6f2"));
    palette.setColor(QPalette::Text, QColor("#263b39"));
    palette.setColor(QPalette::Button, Qt::white);
    palette.setColor(QPalette::ButtonText, QColor("#263b39"));
    palette.setColor(QPalette::Highlight, QColor("#d6e9e2"));
    palette.setColor(QPalette::HighlightedText, QColor("#244c46"));
    palette.setColor(QPalette::PlaceholderText, QColor("#63736e"));
    palette.setColor(QPalette::ToolTipBase, Qt::white);
    palette.setColor(QPalette::ToolTipText, QColor("#263b39"));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#87928c"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#87928c"));
    app.setPalette(palette);
    app.setStyleSheet(R"(
        QWidget { font-size: 14px; }
        QWidget#navigation { background: #253e39; }
        QLabel[role="brand"] { color: #ffffff; font-size: 25px; font-weight: bold; }
        QLabel[role="navCaption"] { color: #c0d3c8; font-size: 12px; }
        QPushButton[role="nav"] { background: transparent; color: #e7eee8; border: none; border-radius: 3px; text-align: left; padding: 13px 10px; }
        QPushButton[role="nav"]:hover { background: #35564e; }
        QPushButton[role="nav"]:checked { background: #446d60; border-left: 3px solid #a7d3b8; color: white; font-weight: bold; }
        QPushButton[role="nav"]:focus { border: 1px solid #a7d3b8; }
        QLabel[role="eyebrow"] { color: #397e6c; font-size: 12px; font-weight: bold; }
        QProgressBar { border: 1px solid #bacac0; background: #edf1eb; border-radius: 3px; text-align: center; color: #263b39; }
        QProgressBar::chunk { background: #9bc5ae; border-radius: 2px; }
        QLabel[role="heading"] { font-size: 23px; font-weight: bold; color: #244c46; }
        QLabel[role="muted"] { color: #64736e; }
        QLabel[role="status"] { background: #e5ece6; color: #35564e; padding: 10px; border-radius: 3px; }
        QMenuBar { background: #ffffff; padding: 4px; }
        QMenuBar::item { padding: 6px 12px; }
        QMenuBar::item:selected, QMenu::item:selected { background: #d6e9e2; color: #244c46; }
        QTabWidget::pane { border: 1px solid #d6ddd5; border-radius: 3px; background: #f3f1ec; }
        QTabBar::tab { background: #e4e9e1; color: #49625a; padding: 11px 18px; margin-right: 4px; border-top-left-radius: 7px; border-top-right-radius: 7px; }
        QTabBar::tab:selected { background: #28665b; color: white; font-weight: bold; }
        QTabBar::tab:!selected:hover { background: #d5e5dc; }
        QGroupBox { background: #ffffff; border: 1px solid #d6ddd5; border-radius: 3px; margin-top: 13px; padding-top: 9px; font-weight: bold; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; color: #35564e; }
        QPushButton { background: #ffffff; color: #304d45; border: 1px solid #bacac0; border-radius: 3px; padding: 7px 14px; min-height: 20px; }
        QPushButton:hover { background: #e4eee7; border-color: #759b89; }
        QPushButton:pressed { background: #c9e0d5; }
        QPushButton[role="primary"] { background: #28665b; color: white; border-color: #28665b; font-weight: bold; }
        QPushButton[role="primary"]:hover { background: #205448; }
        QPushButton[role="danger"] { color: #a23e42; border-color: #e4c6c7; }
        QPushButton[role="danger"]:hover { background: #fceced; }
        QPushButton:disabled { background: #e9ede7; color: #87928c; border-color: #d6ddd5; }
        QLineEdit, QSpinBox, QComboBox { background: white; color: #263b39; border: 1px solid #bacac0; border-radius: 3px; padding: 6px; min-height: 22px; }
        QSpinBox, QComboBox { padding-right: 20px; }
        QLineEdit:focus, QSpinBox:focus, QComboBox:focus, QPushButton:focus { border: 1px solid #397e6c; }
        QTableWidget { background: white; alternate-background-color: #f5f6f2; border: 1px solid #d6ddd5; border-radius: 3px; gridline-color: #e4e8df; selection-background-color: #d6e9e2; selection-color: #244c46; }
        QHeaderView::section { background: #e2e9df; color: #304d45; padding: 9px 6px; border: none; border-right: 1px solid #d6ddd5; border-bottom: 1px solid #d6ddd5; font-weight: bold; }
    )");
}

// Общие параметры таблиц: короткие поля не занимают лишнее место.
// настраивает выделение целой строки, заголовки и чередование цветов
inline void formatTable(QTableWidget* table) {
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(38);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setMinimumSectionSize(65);
    table->horizontalHeader()->setStretchLastSection(false);
    table->setShowGrid(false);
    table->setWordWrap(false);
}
