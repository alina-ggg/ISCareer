#include "AppStyle.h"
#include "UiErrors.h"
#include "MainWindow.h"
#include "LoginDialog.h"
#include <QApplication>
#include <QTranslator>
#include <QLibraryInfo>
#include <QStandardPaths>
#include <QLockFile>
#include <QMessageBox>
#include <QLocale>
#include <QStyleFactory>
#include <filesystem>
#include <stdexcept>
#include <sys/stat.h>
// настраивает Qt и права каталога, проверяет блокировку и открывает главное окно после входа
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("ISCareer");
    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));
    QTranslator translator;
    if (translator.load("qtbase_ru", QLibraryInfo::path(QLibraryInfo::TranslationsPath))) app.installTranslator(&translator);
    else {
        QMessageBox::critical(nullptr, "Ошибка локализации", "Не найден русский перевод Qt. Установите пакет переводов Qt 6 (см. README).");
        return 1;
    }
    applyAppStyle(app);
    try {
        // Новые файлы и каталоги доступны только текущему пользователю Linux.
        umask(0077);
        namespace fs = std::filesystem;
        auto directory = fs::path(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation).toStdString());
        if (directory.empty() || fs::is_symlink(fs::symlink_status(directory))) throw std::runtime_error("Недопустимый каталог данных.");
        fs::create_directories(directory);
        fs::permissions(directory, fs::perms::owner_all, fs::perm_options::replace);
        QLockFile lock(QString::fromStdString((directory / "application.lock").string()));
        if (!lock.tryLock(0)) throw std::runtime_error("Приложение уже запущено или каталог недоступен.");
        AuthManager auth(directory / "credentials.dat");
        bool configured = auth.configured();
        if (!configured && (fs::exists(directory / "resumes.dat") || fs::exists(directory / "vacancies.dat") || fs::exists(directory / "selected_vacancies.dat")))
            throw std::runtime_error("Файл учётных данных отсутствует, но записи существуют. Восстановите учётные данные из резервной копии.");
        LoginDialog login(auth, !configured);
        if (login.exec() != QDialog::Accepted) return 0;
        MainWindow window(directory); window.show();
        return app.exec();
    } catch (const std::exception& e) { QMessageBox::critical(nullptr, "Ошибка запуска", errorText(e)); return 1; }
}
