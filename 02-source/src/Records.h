#pragma once
#include <string>
#include <set>
#include <vector>

// Одинаковые поля двух видов записей позволяют использовать один файловый модуль.
// вид файла для проверки заголовка
enum class RecordKind { Resume = 1, Vacancy = 2, Selected = 3 };
// поля резюме и вакансии
struct Record {
    int id = 0;
    std::string name; // ФИО для резюме, организация для вакансии
    std::string detail; // Образование для резюме, должность для вакансии
    std::string specialization;
    int experience = 0;
    std::set<std::string> skills;
    int salary = 0;
    std::string city;
};
// результат сравнения одной пары
struct MatchResult {
    Record vacancy;
    int percent = 0;
    std::vector<std::string> passed;
    std::vector<std::string> failed;
    std::set<std::string> missingSkills;
};
