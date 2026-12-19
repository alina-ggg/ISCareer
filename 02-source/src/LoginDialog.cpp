#include "UiErrors.h"
#include "LoginDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QDialogButtonBox>
#include <exception>
// строит форму входа и добавляет повтор пароля при первом запуске
LoginDialog::LoginDialog(const AuthManager& manager, bool firstRun, QWidget* parent)
    : QDialog(parent), auth(manager), setupMode(firstRun) {
    setWindowTitle(firstRun ? "Первый запуск — ISCareer" : "Вход — ISCareer");
    resize(520, firstRun ? 390 : 340);
    auto* layout = new QVBoxLayout(this); layout->setContentsMargins(26, 24, 26, 24); layout->setSpacing(14);
    auto* brand = new QLabel("ISCareer / ЛОКАЛЬНЫЙ ДОСТУП", this); brand->setProperty("role", "eyebrow"); layout->addWidget(brand);
    auto* title = new QLabel("Резюме и вакансии специалистов\nпо информационной безопасности", this);
    title->setAlignment(Qt::AlignLeft); title->setProperty("role", "heading"); title->setWordWrap(true);
    layout->addWidget(title);
    auto* subtitle = new QLabel(firstRun ? "Создайте учётные данные. Пароль — не менее 8 байт UTF-8." : "Введите логин и пароль.", this);
    subtitle->setWordWrap(true); subtitle->setProperty("role", "muted"); layout->addWidget(subtitle);
    auto* form = new QFormLayout; form->setSpacing(12); form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow); layout->addLayout(form);
    login = new QLineEdit(this); login->setMaxLength(64); login->setPlaceholderText("Введите логин");
    password = new QLineEdit(this); password->setEchoMode(QLineEdit::Password); password->setMaxLength(256); password->setPlaceholderText("Введите пароль");
    confirmation = new QLineEdit(this); confirmation->setEchoMode(QLineEdit::Password); confirmation->setMaxLength(256);
    form->addRow("Логин", login); form->addRow("Пароль", password);
    if (firstRun) form->addRow("Повторите пароль", confirmation); else confirmation->hide();
    auto* buttons = new QDialogButtonBox(this);
    auto* enter = buttons->addButton(firstRun ? "Создать и войти" : "Войти", QDialogButtonBox::AcceptRole);
    buttons->addButton("Выход", QDialogButtonBox::RejectRole);
    layout->addWidget(buttons);
    enter->setProperty("role", "primary"); enter->setDefault(true);
    connect(enter, &QPushButton::clicked, this, &LoginDialog::submit);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}
// проверяет ввод, вызывает настройку либо проверку пароля и закрывает окно при успехе
void LoginDialog::submit() {
    try {
        if (setupMode) {
            if (password->text() != confirmation->text()) { QMessageBox::warning(this, "Ошибка", "Пароли не совпадают."); return; }
            auth.setup(login->text().toStdString(), password->text().toStdString());
        } else if (!auth.verify(login->text().toStdString(), password->text().toStdString())) {
            QMessageBox::warning(this, "Вход запрещён", "Неверный логин или пароль.");
            password->clear(); password->setFocus(); return;
        }
        password->clear(); confirmation->clear(); accept();
    } catch (const std::exception& e) { QMessageBox::warning(this, "Ошибка авторизации", errorText(e)); }
}
