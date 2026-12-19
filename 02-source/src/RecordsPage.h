#pragma once
#include "RecordService.h"
#include <QWidget>
class QTableWidget;
class QComboBox;
class QSpinBox;
class QLineEdit;
class QLabel;
// создаёт панель команд, строку поиска, фильтры и таблицу выбранного раздела
class RecordsPage : public QWidget {
    const BinaryStorage& storage;
    RecordKind kind;
    RecordService service;
    QTableWidget* table;
    QComboBox *sortField, *direction;
    QSpinBox *minSalary, *maxSalary, *minExperience;
    QLineEdit *searchName, *specialization, *city;
    QLabel* status;
    int selectedId() const;
    void createFile();
    void addRecord();
    void editRecord();
    void deleteRecord();
    void search();
    void appendRow(const Record& r);
    void showRows(const std::vector<Record>& records);
    void resetFilter();
    void run(const std::function<void()>& operation);
public:
    RecordsPage(const BinaryStorage& file, RecordKind type, QWidget* parent = nullptr);
    void refresh();
};
