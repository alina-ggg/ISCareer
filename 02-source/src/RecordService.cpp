#include "RecordService.h"
#include <algorithm>
#include <stdexcept>
namespace {
// сравнивает два значения выбранного поля
bool less(const Record& a, const Record& b, SortField field) {
    switch (field) {
    case SortField::Id: return a.id < b.id;
    case SortField::Name: return a.name < b.name;
    case SortField::Detail: return a.detail < b.detail;
    case SortField::Specialization: return a.specialization < b.specialization;
    case SortField::Experience: return a.experience < b.experience;
    case SortField::Salary: return a.salary < b.salary;
    case SortField::City: return a.city < b.city;
    }
    return false;
}
}
// отбирает строки по всем активным условиям и сортирует копию для просмотра
std::vector<Record> RecordService::view(const BinaryStorage& storage, const Filter& filter,
                                        SortField field, bool ascending) const {
    if (filter.minSalary > filter.maxSalary) throw std::invalid_argument("Минимальная зарплата больше максимальной.");
    std::vector<Record> rows;
    storage.visit([&](const Record& r) {
        if ((!filter.specialization.empty() && r.specialization != filter.specialization) ||
            (!filter.city.empty() && r.city != filter.city) || r.salary < filter.minSalary ||
            r.salary > filter.maxSalary || r.experience < filter.minExperience) return;
        rows.push_back(r);
    });
    std::sort(rows.begin(), rows.end(), [&](const Record& a, const Record& b) {
        if (!less(a, b, field) && !less(b, a, field)) return a.id < b.id;
        return ascending ? less(a, b, field) : less(b, a, field);
    });
    return rows;
}
