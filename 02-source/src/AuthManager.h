#pragma once
#include <filesystem>
#include <string>
// сохраняет путь к файлу учётных данных
class AuthManager {
    std::filesystem::path path;
public:
    explicit AuthManager(std::filesystem::path file);
    bool configured() const;
    void setup(const std::string& login, const std::string& password) const;
    bool verify(const std::string& login, const std::string& password) const;
};
