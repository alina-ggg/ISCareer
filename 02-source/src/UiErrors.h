#pragma once
#include <QString>
#include <exception>
#include <filesystem>
#include <new>
// преобразует исключения в понятные сообщения на русском языке
inline QString errorText(const std::exception& error) {
    if (dynamic_cast<const std::filesystem::filesystem_error*>(&error))
        return "Ошибка файловой системы. Проверьте наличие файлов и права доступа.";
    if (dynamic_cast<const std::bad_alloc*>(&error)) return "Недостаточно оперативной памяти.";
    return QString::fromUtf8(error.what());
}
