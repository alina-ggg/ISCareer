#pragma once
#include "BinaryStorage.h"
// сравнивает резюме с вакансиями и формирует выборку
class MatchingService {
public:
    static constexpr int threshold = 80;
    MatchResult compare(const Record& resume, const Record& vacancy) const;
    std::vector<MatchResult> match(const Record& resume, const BinaryStorage& vacancies) const;
    int select(const Record& resume, const BinaryStorage& vacancies, const BinaryStorage& selected) const;
};
