#include "BinaryStorage.h"
#include "Validation.h"
#include <fstream>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <cstdlib>
#include <unistd.h>
#include <cstdio>

namespace fs = std::filesystem;
namespace {
// записывает четыре байта начиная с младшего
void writeNumber(std::ostream& out, std::uint32_t n) {
    for (int i = 0; i < 4; ++i) out.put(static_cast<char>((n >> (i * 8)) & 255));
}
// читает четыре байта и отклоняет число выше заданной границы
std::uint32_t readNumber(std::istream& in, std::uint32_t max) {
    std::uint32_t n = 0;
    for (int i = 0; i < 4; ++i) {
        int c = in.get();
        if (c == EOF) throw std::runtime_error("Неполная бинарная запись.");
        n |= static_cast<std::uint32_t>(c) << (i * 8);
    }
    if (n > max) throw std::runtime_error("Неверное числовое поле в файле.");
    return n;
}
// сохраняет длину и байты строки без завершающего нуля
void writeText(std::ostream& out, const std::string& value) {
    writeNumber(out, static_cast<std::uint32_t>(value.size()));
    out.write(value.data(), static_cast<std::streamsize>(value.size()));
}
// проверяет длину до выделения памяти и читает ровно указанное число байтов
std::string readText(std::istream& in, std::uint32_t max) {
    std::string value(readNumber(in, max), '\0');
    if (!in.read(value.data(), static_cast<std::streamsize>(value.size())))
        throw std::runtime_error("Неполная строка в файле.");
    return value;
}
// записывает проверенные поля в порядке формата ISC1
void writeRecord(std::ostream& out, const Record& r) {
    writeNumber(out, r.id); writeText(out, r.name); writeText(out, r.detail);
    writeText(out, r.specialization); writeNumber(out, r.experience);
    writeNumber(out, static_cast<std::uint32_t>(r.skills.size()));
    for (const auto& skill : r.skills) writeText(out, skill);
    writeNumber(out, r.salary); writeText(out, r.city);
    if (!out) throw std::runtime_error("Ошибка записи данных.");
}
// восстанавливает запись, отклоняет повтор навыка и вызывает validate
Record readRecord(std::istream& in) {
    Record r;
    r.id = static_cast<int>(readNumber(in, 1000000000));
    r.name = readText(in, 256); r.detail = readText(in, 256);
    r.specialization = readText(in, 256);
    r.experience = static_cast<int>(readNumber(in, 70));
    auto count = readNumber(in, 50);
    for (std::uint32_t i = 0; i < count; ++i) {
        if (!r.skills.insert(readText(in, 128)).second) throw std::runtime_error("Повтор навыка в файле.");
    }
    r.salary = static_cast<int>(readNumber(in, 10000000)); r.city = readText(in, 128);
    validate(r);
    return r;
}
}
// передаёт временный поток функции записи и заменяет целевой файл после закрытия потока
void atomicWrite(const fs::path& path, const std::function<void(std::ostream&)>& writer) {
    // Уникальный временный файл создаётся в том же каталоге с правами 0600.
    // mkstemp — небольшое Linux-специфичное дополнение к стандартным потокам C++.
    if (fs::is_symlink(fs::symlink_status(path)))
        throw std::runtime_error("Символические ссылки для файлов данных запрещены.");
    std::string pattern = path.string() + ".tmp.XXXXXX";
    int descriptor = mkstemp(pattern.data());
    if (descriptor < 0) throw std::runtime_error("Не удалось создать временный файл.");
    fs::path temporary(pattern);
    try {
        if (close(descriptor) != 0) throw std::runtime_error("Ошибка закрытия временного файла.");
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("Не удалось открыть временный файл для записи.");
        writer(out);
        out.flush();
        if (!out) throw std::runtime_error("Ошибка записи временного файла.");
        out.close();
        if (!out) throw std::runtime_error("Ошибка закрытия временного файла.");
        // В Linux rename в пределах одного каталога атомарно заменяет имя файла.
        std::error_code error;
        fs::rename(temporary, path, error);
        if (error) throw std::runtime_error("Не удалось заменить исходный файл.");
    } catch (...) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        throw;
    }
}
// запоминает путь и ожидаемый вид записей
BinaryStorage::BinaryStorage(fs::path file, RecordKind type) : path(std::move(file)), kind(type) {}
// выбирает следующий свободный внутренний ключ без массива записей
int BinaryStorage::nextId() const {
    int next = 1;
    visit([&](const Record& r) { if (next <= r.id) next = r.id + 1; });
    if (next > 1000000000) {
        next = 1;
        while (next <= 1000000000 && find(next)) ++next;
        if (next > 1000000000) throw std::runtime_error("Достигнут предел числа записей.");
    }
    return next;
}
// проверяет наличие пути к файлу
bool BinaryStorage::exists() const { return fs::exists(path); }
// запрещает прямое редактирование результата отбора
void BinaryStorage::requireWritableKind() const {
    if (kind == RecordKind::Selected) throw std::runtime_error("Второй файл доступен только для формирования и просмотра.");
}
// записывает заголовок и передаёт поток обработчику содержимого
void BinaryStorage::replace(const std::function<void(std::ostream&)>& writer) const {
    atomicWrite(path, [&](std::ostream& out) {
        out.write("ISC1", 4); out.put(static_cast<char>(kind));
        writer(out);
    });
}
// создаёт пустой файл или файл с первой проверенной записью
void BinaryStorage::create(const std::optional<Record>& first) const {
    requireWritableKind();
    if (first) validate(*first);
    replace([&](std::ostream& out) { if (first) writeRecord(out, *first); });
}
// проверяет заголовок и последовательно передаёт записи обработчику
void BinaryStorage::visit(const std::function<void(const Record&)>& visitor) const {
    if (fs::is_symlink(fs::symlink_status(path))) throw std::runtime_error("Символические ссылки запрещены.");
    if (!fs::is_regular_file(path)) throw std::runtime_error("Файл отсутствует или не является обычным файлом.");
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Не удалось открыть файл: " + path.filename().string());
    char header[4];
    if (!in.read(header, 4) || std::string(header, 4) != "ISC1" || in.get() != static_cast<int>(kind))
        throw std::runtime_error("Неверный формат бинарного файла.");
    while (true) {
        if (in.peek() == EOF) {
            if (in.bad() || !in.eof()) throw std::runtime_error("Ошибка чтения файла.");
            break;
        }
        visitor(readRecord(in));
    }
}
// возвращает запись по внутреннему ключу или пустое значение и выявляет повтор ключа
std::optional<Record> BinaryStorage::find(int id) const {
    std::optional<Record> result;
    visit([&](const Record& r) {
        if (r.id == id) {
            if (result) throw std::runtime_error("В файле обнаружены повторяющиеся ключи.");
            result = r;
        }
    });
    return result;
}
// проверяет уникальность ключа и дописывает запись через временную копию
void BinaryStorage::add(const Record& record) const {
    requireWritableKind(); validate(record);
    if (find(record.id)) throw std::invalid_argument("Такая запись уже существует.");
    replace([&](std::ostream& out) {
        visit([&](const Record& r) { writeRecord(out, r); });
        writeRecord(out, record);
    });
}
// сохраняет ключ и заменяет поля только выбранной записи
void BinaryStorage::update(int id, const Record& record) const {
    requireWritableKind(); validate(record);
    if (record.id != id) throw std::invalid_argument("Нарушена целостность записи.");
    if (!find(id)) throw std::runtime_error("Запись не найдена.");
    replace([&](std::ostream& out) {
        visit([&](const Record& r) { writeRecord(out, r.id == id ? record : r); });
    });
}
// копирует все записи, кроме удаляемой
void BinaryStorage::remove(int id) const {
    requireWritableKind();
    if (!find(id)) throw std::runtime_error("Запись не найдена.");
    replace([&](std::ostream& out) {
        visit([&](const Record& r) { if (r.id != id) writeRecord(out, r); });
    });
}
// переносит в выходной файл вакансии, для которых условие истинно
void BinaryStorage::selectFrom(const BinaryStorage& source, const std::function<bool(const Record&)>& predicate) const {
    if (kind != RecordKind::Selected || source.kind != RecordKind::Vacancy || path == source.path)
        throw std::invalid_argument("Неверные файлы для отбора.");
    replace([&](std::ostream& out) {
        source.visit([&](const Record& r) { if (predicate(r)) writeRecord(out, r); });
    });
}
