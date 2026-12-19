#include "AuthManager.h"
#include "BinaryStorage.h"
#include "Validation.h"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>
#include <array>
#include <fstream>
#include <stdexcept>
#include <utility>
namespace {
using Salt = std::array<unsigned char, 16>;
using Hash = std::array<unsigned char, 32>;
constexpr int iterations = 600000; // версия ISA1 фиксирует параметры
// получает проверочное значение из пароля и соли с помощью OpenSSL
Hash derive(const std::string& password, const Salt& salt) {
    if (password.size() > 256) throw std::invalid_argument("Слишком длинный пароль.");
    Hash hash{};
    if (PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()), salt.data(),
                         static_cast<int>(salt.size()), iterations, EVP_sha256(),
                         static_cast<int>(hash.size()), hash.data()) != 1)
        throw std::runtime_error("Ошибка вычисления хеша пароля.");
    return hash;
}
}
// сохраняет путь к файлу учётных данных
AuthManager::AuthManager(std::filesystem::path file) : path(std::move(file)) {}
// определяет наличие файла или ссылки перед выбором режима входа
bool AuthManager::configured() const { return std::filesystem::exists(path) || std::filesystem::is_symlink(std::filesystem::symlink_status(path)); }
// проверяет параметры новой учётной записи, создаёт соль и сохраняет проверочное значение
void AuthManager::setup(const std::string& login, const std::string& password) const {
    if (configured()) throw std::runtime_error("Учётные данные уже существуют.");
    if (login.empty() || login.size() > 64 || trim(login) != login || password.size() < 8 || password.size() > 256)
        throw std::invalid_argument("Логин: 1–64 байта, пароль: 8–256 байт UTF-8.");
    Salt salt{};
    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1) throw std::runtime_error("Ошибка генерации соли.");
    Hash hash = derive(password, salt);
    atomicWrite(path, [&](std::ostream& out) {
        out.write("ISA1", 4); out.put(static_cast<char>(login.size()));
        out.write(login.data(), static_cast<std::streamsize>(login.size()));
        out.write(reinterpret_cast<const char*>(salt.data()), salt.size());
        out.write(reinterpret_cast<const char*>(hash.data()), hash.size());
    });
}
// читает параметры, вычисляет значение повторно и проверяет его вместе с логином
bool AuthManager::verify(const std::string& login, const std::string& password) const {
    if (std::filesystem::is_symlink(std::filesystem::symlink_status(path))) throw std::runtime_error("Неверный файл учётных данных.");
    if (!std::filesystem::is_regular_file(path)) throw std::runtime_error("Файл учётных данных отсутствует или имеет неверный тип.");
    std::ifstream in(path, std::ios::binary);
    char magic[4];
    if (!in.read(magic, 4) || std::string(magic, 4) != "ISA1") throw std::runtime_error("Не удалось прочитать учётные данные.");
    int size = in.get();
    if (size < 1 || size > 64) throw std::runtime_error("Повреждён файл учётных данных.");
    std::string savedLogin(size, '\0');
    Salt salt{}; Hash savedHash{};
    if (!in.read(savedLogin.data(), size) || !in.read(reinterpret_cast<char*>(salt.data()), salt.size()) ||
        !in.read(reinterpret_cast<char*>(savedHash.data()), savedHash.size()) || in.peek() != EOF || in.bad())
        throw std::runtime_error("Повреждён файл учётных данных.");
    if (password.size() > 256) return false;
    Hash actual = derive(password, salt);
    return CRYPTO_memcmp(actual.data(), savedHash.data(), actual.size()) == 0 && login == savedLogin;
}
