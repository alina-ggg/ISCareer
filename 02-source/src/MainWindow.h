#pragma once
#include "BinaryStorage.h"
#include "MatchingService.h"
#include <QMainWindow>
class QComboBox;
class QTableWidget;
class QLabel;
// связывает четыре раздела с меню и обновляет список резюме при переходе к подбору
class MainWindow : public QMainWindow {
    BinaryStorage resumes, vacancies, selected;
    MatchingService matcher;
    QComboBox* profiles;
    QTableWidget *matches, *selectedTable;
    QLabel *matchStatus, *selectedStatus;
    Record chosenResume() const;
    void match();
    void generate();
    void viewSelected();
    void run(const std::function<void()>& operation);
public:
    explicit MainWindow(const std::filesystem::path& directory);
};
