#pragma once
#include "Records.h"
#include <filesystem>
#include <functional>
#include <optional>
#include <iosfwd>

// Файловые операции работают последовательно, без загрузки всего файла.
// запоминает путь и ожидаемый вид записей
class BinaryStorage {
    std::filesystem::path path;
    RecordKind kind;
    void replace(const std::function<void(std::ostream&)>& writer) const;
    void requireWritableKind() const;
public:
    BinaryStorage(std::filesystem::path file, RecordKind type);
    int nextId() const;
    bool exists() const;
    void create(const std::optional<Record>& first = std::nullopt) const;
    void visit(const std::function<void(const Record&)>& visitor) const;
    std::optional<Record> find(int id) const;
    void add(const Record& record) const;
    void update(int id, const Record& record) const;
    void remove(int id) const;
    void selectFrom(const BinaryStorage& source, const std::function<bool(const Record&)>& predicate) const;
};
// Общая безопасная запись файла (применяется и для учётных данных).
void atomicWrite(const std::filesystem::path& path, const std::function<void(std::ostream&)>& writer);
