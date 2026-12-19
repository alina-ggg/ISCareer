#pragma once
#include "BinaryStorage.h"
// поля сортировки списка
enum class SortField { Id, Name, Detail, Specialization, Experience, Salary, City };
// условия совместной фильтрации записей
struct Filter {
    std::string specialization;
    std::string city;
    int minSalary = 0;
    int maxSalary = 10000000;
    int minExperience = 0;
};
// фильтрует и сортирует копии записей для просмотра
class RecordService {
public:
    std::vector<Record> view(const BinaryStorage& storage, const Filter& filter = {},
                             SortField field = SortField::Id, bool ascending = true) const;
};
