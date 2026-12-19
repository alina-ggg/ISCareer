#include "AuthManager.h"
#include "MatchingService.h"
#include "RecordService.h"
#include "Validation.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <iterator>
#include <cstdlib>
#include <unistd.h>
namespace fs = std::filesystem;
void check(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
template<class F> void rejects(F operation) {
    bool failed = false; try { operation(); } catch (const std::exception&) { failed = true; }
    check(failed, "Ожидалась ошибка");
}
std::string bytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary); check(bool(in), "Не удалось прочитать тестовый файл");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
int main() {
    std::string pattern = (fs::temp_directory_path() / "iscareer-test-XXXXXX").string();
    char* dir = mkdtemp(pattern.data()); if (!dir) return 1;
    fs::path p(dir);
    try {
        AuthManager auth(p / "credentials.dat"); check(!auth.configured(), "К01: начальное состояние");
        rejects([&] { auth.setup("test", "short"); }); auth.setup("test", "test-password-123");
        check(auth.configured(), "К01: настройка"); check(auth.verify("test", "test-password-123"), "К02: вход");
        check(!auth.verify("test", "wrong"), "К02: неверный пароль"); check(!auth.verify("other", "test-password-123"), "К02: неверный логин");
        check(bytes(p / "credentials.dat").find("test-password-123") == std::string::npos, "Пароль сохранён открыто");
        rejects([&] { auth.setup("other", "other-password"); });
        AuthManager auth2(p / "credentials2.dat"); auth2.setup("test", "test-password-123");
        check(bytes(p / "credentials.dat") != bytes(p / "credentials2.dat"), "Соль должна отличаться");
        std::cout << "К01–К02: прикладные проверки пройдены\n";
        BinaryStorage resumes(p / "resumes.dat", RecordKind::Resume), vacancies(p / "vacancies.dat", RecordKind::Vacancy), selected(p / "selected.dat", RecordKind::Selected);
        RecordService service; MatchingService matcher;
        rejects([&] { resumes.visit([](const Record&) {}); }); resumes.create();
        check(service.view(resumes).empty(), "К04: пустой файл");
        Record r{1,"Иван Петров","Высшее","Аналитик SOC",3,{"Linux","SIEM","TCP/IP"},100000,"Новосибирск"};
        resumes.add(r); check(resumes.find(1)->name == r.name, "К03/К05: запись UTF-8");
        rejects([&] { resumes.add(r); });
        Record other = r; other.id = 2; other.name = "Анна Соколова"; resumes.add(other);
        auto before = bytes(p / "resumes.dat");
        auto invalid = r; invalid.salary = -1; rejects([&] { resumes.update(1, invalid); });
        check(bytes(p / "resumes.dat") == before, "К10: исходный файл изменён после ошибки");
        r.experience = 4; resumes.update(1, r); check(resumes.find(1)->experience == 4 && resumes.find(2)->name == other.name, "К05: изменение");
        resumes.remove(2); check(!resumes.find(2) && resumes.find(1), "К05/К06: удаление/поиск");
        rejects([&] { resumes.remove(99); }); check(!resumes.find(99), "К06: отсутствующий ключ");
        Record v{1,"ООО Вектор","Аналитик","Аналитик SOC",2,{"Linux","SIEM"},120000,"Новосибирск"};
        vacancies.create(v); Record v2 = v; v2.id = 2; v2.city = "Омск"; v2.salary = 110000; vacancies.add(v2);
        Record v3{3,"ООО Горизонт","Инженер","Сетевая безопасность",10,{"CISSP"},50000,"Москва"}; vacancies.add(v3);
        auto results = matcher.match(r, vacancies);
        check(results.size() == 3 && results[0].percent == 100 && results[1].percent == 80 && results[2].percent == 0, "К12: проценты");
        before = bytes(p / "vacancies.dat"); check(matcher.select(r, vacancies, selected) == 2, "К07: отбор");
        check(bytes(p / "vacancies.dat") == before, "К07: исходный файл изменён");
        BinaryStorage reopened(p / "selected.dat", RecordKind::Selected);
        check(service.view(reopened).size() == 2 && reopened.find(2), "К08: повторное чтение второго файла");
        auto sorted = service.view(vacancies, {}, SortField::Salary, false);
        check(sorted[0].id == 1 && sorted[2].id == 3, "К09: сортировка");
        Filter filter; filter.city = "Омск"; check(service.view(vacancies, filter).size() == 1, "К09: фильтрация");
        filter.minSalary = 200; filter.maxSalary = 100; rejects([&] { service.view(vacancies, filter); });
        check(bytes(p / "vacancies.dat") == before, "К09: сортировка изменила файл");
        // Повреждение конца файла не должно приводить к перезаписи исходных данных.
        std::ofstream(p / "vacancies.dat", std::ios::binary | std::ios::app).put('\1');
        auto damaged = bytes(p / "vacancies.dat"); rejects([&] { vacancies.remove(1); });
        rejects([&] { matcher.select(r, vacancies, selected); });
        check(bytes(p / "vacancies.dat") == damaged && service.view(reopened).size() == 2, "К10: сохранность при повреждении");
        BinaryStorage invalidFile(p / "bad.dat", RecordKind::Resume); std::ofstream(p / "bad.dat") << "bad";
        rejects([&] { invalidFile.find(1); });
        before = bytes(p / "resumes.dat");
        rejects([&] { atomicWrite(p / "resumes.dat", [](std::ostream& out) { out << "partial"; throw std::runtime_error("test"); }); });
        check(bytes(p / "resumes.dat") == before, "К10: откат записи");
        BinaryStorage blocked(p / "nonexistent-dir" / "file.dat", RecordKind::Resume); rejects([&] { blocked.create(); });
        // Проверка прав доступа выполняется от обычного пользователя.
        if (geteuid() != 0) {
            fs::permissions(p / "resumes.dat", fs::perms::none);
            rejects([&] { resumes.find(1); });
            fs::permissions(p / "resumes.dat", fs::perms::owner_read | fs::perms::owner_write);
            fs::permissions(p, fs::perms::owner_read | fs::perms::owner_exec);
            rejects([&] { resumes.remove(1); });
            fs::permissions(p, fs::perms::owner_all);
            check(bytes(p / "resumes.dat") == before, "К10: изменение при отказе в записи");
            std::cout << "К10: отказ в чтении и записи проверен без root\n";
        }
        BinaryStorage newSession(p / "resumes.dat", RecordKind::Resume); AuthManager newAuth(p / "credentials.dat");
        check(newSession.find(1)->experience == 4 && newAuth.verify("test", "test-password-123"), "К11: повторное открытие");
        std::cout << "К03–К12: прикладные проверки пройдены (без GUI)\n";
        fs::remove_all(p); return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; fs::remove_all(p); return 1; }
}
