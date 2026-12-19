#include "Validation.h"
#include <sstream>
#include <stdexcept>

// удаляет пробелы, табуляцию и переводы строк по краям строки
std::string trim(const std::string& value) {
    auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}
// разбивает ввод по точке с запятой и исключает пустые и повторные навыки
std::set<std::string> parseSkills(const std::string& value) {
    std::istringstream input(value);
    std::string skill;
    std::set<std::string> result;
    while (std::getline(input, skill, ';')) {
        skill = trim(skill);
        if (!skill.empty()) result.insert(skill);
    }
    return result;
}
// соединяет элементы множества для вывода в карточке
std::string joinSkills(const std::set<std::string>& values) {
    std::string result;
    for (const auto& value : values) {
        if (!result.empty()) result += "; ";
        result += value;
    }
    return result;
}
// проверяет длину в байтах, пробелы по краям, управляющие символы и корректность UTF-8
static void checkText(const std::string& value, const std::string& field, std::size_t limit) {
    if (trim(value).empty() || value.size() > limit || trim(value) != value)
        throw std::invalid_argument(field + ": заполните поле (не более " + std::to_string(limit) + " байт UTF-8).");
    for (unsigned char c : value) {
        if (c < 32 || c == 127) throw std::invalid_argument(field + ": недопустимый управляющий символ.");
    }
    // Проверка корректности последовательностей UTF-8 перед сохранением и после чтения.
    for (std::size_t i = 0; i < value.size();) {
        unsigned char c = value[i++];
        if (c < 128) continue;
        unsigned int code = 0, min = 0;
        int count = 0;
        if (c >= 0xC2 && c <= 0xDF) { code = c & 31; count = 1; min = 0x80; }
        else if (c >= 0xE0 && c <= 0xEF) { code = c & 15; count = 2; min = 0x800; }
        else if (c >= 0xF0 && c <= 0xF4) { code = c & 7; count = 3; min = 0x10000; }
        else throw std::invalid_argument(field + ": неверная кодировка UTF-8.");
        while (count-- > 0) {
            if (i >= value.size()) throw std::invalid_argument(field + ": неполная строка UTF-8.");
            unsigned char next = value[i++];
            if ((next & 0xC0) != 0x80) throw std::invalid_argument(field + ": неверная кодировка UTF-8.");
            code = (code << 6) | (next & 63);
        }
        if (code < min || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF))
            throw std::invalid_argument(field + ": неверная кодировка UTF-8.");
    }
}
// проверяет числовые границы, обязательные поля и ограничения списка навыков
void validate(const Record& record) {
    if (record.id < 1 || record.id > 1000000000) throw std::invalid_argument("Повреждён служебный номер записи.");
    checkText(record.name, "ФИО / организация", 256);
    checkText(record.detail, "Образование / должность", 256);
    checkText(record.specialization, "Специализация", 256);
    checkText(record.city, "Город", 128);
    if (record.experience < 0 || record.experience > 70) throw std::invalid_argument("Опыт: от 0 до 70 лет.");
    if (record.salary < 0 || record.salary > 10000000) throw std::invalid_argument("Зарплата: от 0 до 10000000 рублей.");
    if (record.skills.size() > 50) throw std::invalid_argument("Не более 50 навыков.");
    for (const auto& skill : record.skills) {
        checkText(skill, "Навык", 128);
        if (skill.find(';') != std::string::npos) throw std::invalid_argument("Навык не может содержать точку с запятой.");
    }
}
