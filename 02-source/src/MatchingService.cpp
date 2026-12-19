#include "MatchingService.h"
#include <algorithm>
// сопоставляет пять условий, вычисляет процент и перечисляет недостающие навыки
MatchResult MatchingService::compare(const Record& resume, const Record& vacancy) const {
    MatchResult result;
    result.vacancy = vacancy;
    auto check = [&](bool ok, const std::string& criterion) {
        if (ok) result.passed.push_back(criterion);
        else result.failed.push_back(criterion);
    };
    for (const auto& skill : vacancy.skills)
        if (resume.skills.count(skill) == 0) result.missingSkills.insert(skill);
    check(resume.specialization == vacancy.specialization, "Специализация");
    check(resume.experience >= vacancy.experience, "Опыт");
    check(result.missingSkills.empty(), "Навыки");
    check(vacancy.salary >= resume.salary, "Зарплата");
    check(resume.city == vacancy.city, "Город");
    result.percent = static_cast<int>(result.passed.size()) * 100 / 5;
    return result;
}
// сортирует оценки по убыванию, при равенстве использует внутренний ключ
std::vector<MatchResult> MatchingService::match(const Record& resume, const BinaryStorage& vacancies) const {
    std::vector<MatchResult> results;
    vacancies.visit([&](const Record& v) { results.push_back(compare(resume, v)); });
    std::sort(results.begin(), results.end(), [](const MatchResult& a, const MatchResult& b) {
        return a.percent == b.percent ? a.vacancy.id < b.vacancy.id : a.percent > b.percent;
    });
    return results;
}
// передаёт в selectFrom условие достижения порога и возвращает число отобранных вакансий
int MatchingService::select(const Record& resume, const BinaryStorage& vacancies, const BinaryStorage& selected) const {
    int count = 0;
    selected.selectFrom(vacancies, [&](const Record& vacancy) {
        bool fits = compare(resume, vacancy).percent >= threshold;
        if (fits) ++count;
        return fits;
    });
    return count;
}
