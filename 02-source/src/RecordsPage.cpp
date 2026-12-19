#include "AppStyle.h"
#include "UiErrors.h"
#include "RecordsPage.h"
#include "RecordDialog.h"
#include "Validation.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QTableWidget>
#include <QStringList>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QLabel>
#include <QMessageBox>
#include <stdexcept>

// создаёт панель команд, строку поиска, фильтры и таблицу выбранного раздела
RecordsPage::RecordsPage(const BinaryStorage& file, RecordKind type, QWidget* parent)
    : QWidget(parent), storage(file), kind(type) {
    bool resume = kind == RecordKind::Resume;
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 16); layout->setSpacing(12);
    auto* heading = new QLabel(resume ? "Резюме специалистов" : "Вакансии специалистов", this);
    heading->setProperty("role", "heading"); layout->addWidget(heading);
    auto* intro = new QLabel(resume ? "Учёт профессиональных профилей" : "Требования работодателей", this);
    intro->setProperty("role", "muted"); layout->addWidget(intro);
    auto* actionsBox = new QWidget(this); layout->addWidget(actionsBox);
    auto* toolbar = new QHBoxLayout(actionsBox); toolbar->setSpacing(6); toolbar->setContentsMargins(0, 0, 0, 0);
    auto action = [&](const QString& label, void (RecordsPage::*method)()) {
        auto* button = new QPushButton(label, this); toolbar->addWidget(button);
        if (label == "Добавить") button->setProperty("role", "primary");
        if (label == "Удалить") button->setProperty("role", "danger");
        connect(button, &QPushButton::clicked, this, [this, method] { run([&] { (this->*method)(); }); });
    };
    action("Создать файл", &RecordsPage::createFile); action("Добавить", &RecordsPage::addRecord);
    action("Изменить", &RecordsPage::editRecord); action("Удалить", &RecordsPage::deleteRecord);
    action("Обновить", &RecordsPage::refresh); toolbar->addStretch();
    auto* searchBox = new QWidget(this); layout->addWidget(searchBox);
    auto* searchBar = new QHBoxLayout(searchBox); searchBar->setContentsMargins(0, 0, 0, 0);
    searchName = new QLineEdit(this); searchName->setMinimumWidth(280); searchName->setPlaceholderText("Точное совпадение с учётом регистра");
    searchBar->addWidget(new QLabel(resume ? "Поиск по ФИО" : "Поиск по организации", this)); searchBar->addWidget(searchName);
    auto* find = new QPushButton("Найти в файле", this); searchBar->addWidget(find); searchBar->addStretch();
    connect(find, &QPushButton::clicked, this, [this] { run([&] { search(); }); });
    auto* filterToggle = new QPushButton("Показать параметры сортировки и фильтрации", this);
    filterToggle->setCheckable(true); layout->addWidget(filterToggle, 0, Qt::AlignLeft);
    auto* box = new QGroupBox("Параметры отображения", this); layout->addWidget(box);
    box->hide();
    connect(filterToggle, &QPushButton::toggled, this, [box, filterToggle](bool visible) {
        box->setVisible(visible);
        filterToggle->setText(visible ? "Скрыть параметры сортировки и фильтрации" : "Показать параметры сортировки и фильтрации");
    });
    auto* grid = new QGridLayout(box); grid->setHorizontalSpacing(12); grid->setVerticalSpacing(8);
    grid->setColumnStretch(1, 1); grid->setColumnStretch(3, 1);
    sortField = new QComboBox(box); sortField->addItems({"По порядку добавления", resume ? "ФИО" : "Организация", resume ? "Образование" : "Должность", "Специализация", "Опыт", "Зарплата", "Город"});
    direction = new QComboBox(box); direction->addItems({"По возрастанию", "По убыванию"});
    specialization = new QLineEdit(box); specialization->setPlaceholderText("Любая");
    city = new QLineEdit(box); city->setPlaceholderText("Любой");
    minSalary = new QSpinBox(box); minSalary->setRange(0, 10000000);
    maxSalary = new QSpinBox(box); maxSalary->setRange(0, 10000000); maxSalary->setValue(10000000);
    minExperience = new QSpinBox(box); minExperience->setRange(0, 70);
    grid->addWidget(new QLabel("Поле", box), 0, 0); grid->addWidget(sortField, 0, 1); grid->addWidget(direction, 0, 2, 1, 2);
    grid->addWidget(new QLabel("Специализация", box), 1, 0); grid->addWidget(specialization, 1, 1);
    grid->addWidget(new QLabel("Город", box), 1, 2); grid->addWidget(city, 1, 3);
    grid->addWidget(new QLabel("Зарплата от", box), 2, 0); grid->addWidget(minSalary, 2, 1);
    grid->addWidget(new QLabel("до", box), 2, 2); grid->addWidget(maxSalary, 2, 3);
    grid->addWidget(new QLabel("Опыт от (лет)", box), 3, 0); grid->addWidget(minExperience, 3, 1);
    auto* apply = new QPushButton("Применить", box); auto* reset = new QPushButton("Сбросить", box);
    apply->setProperty("role", "primary");
    auto* filterButtons = new QHBoxLayout; filterButtons->addStretch(); filterButtons->addWidget(reset); filterButtons->addWidget(apply);
    grid->addLayout(filterButtons, 3, 2, 1, 2);
    connect(apply, &QPushButton::clicked, this, &RecordsPage::refresh);
    connect(reset, &QPushButton::clicked, this, [this] { resetFilter(); refresh(); });
    auto* tableTitle = new QLabel("ЗАПИСИ ИСХОДНОГО ФАЙЛА", this); tableTitle->setProperty("role", "eyebrow"); layout->addWidget(tableTitle);
    table = new QTableWidget(0, 8, this); layout->addWidget(table, 1);
    table->setHorizontalHeaderLabels({"№", resume ? "ФИО" : "Организация", resume ? "Образование" : "Должность", "Специализация", "Опыт, лет", "Навыки", "Зарплата, руб.", "Город"});
    formatTable(table);
    const int widths[] = {50, 155, 125, 155, 90, 145, 125, 100};
    for (int i = 0; i < 8; ++i) table->setColumnWidth(i, widths[i]);
    table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    status = new QLabel(this); status->setWordWrap(true); status->setProperty("role", "status"); layout->addWidget(status);
    refresh();
}
// выполняет обработчик команды и показывает сообщение при исключении
void RecordsPage::run(const std::function<void()>& operation) {
    try { operation(); } catch (const std::exception& e) { QMessageBox::warning(this, "Операция не выполнена", errorText(e)); }
}
// очищает таблицу и выводит переданный набор строк
void RecordsPage::showRows(const std::vector<Record>& rows) {
    table->setRowCount(0);
    for (const auto& r : rows) appendRow(r);
}
// добавляет строку с порядковым номером и сохраняет ключ в скрытых данных ячейки
void RecordsPage::appendRow(const Record& r) {
    int row = table->rowCount(); table->insertRow(row);
    QStringList values = {QString::number(row + 1), QString::fromStdString(r.name), QString::fromStdString(r.detail), QString::fromStdString(r.specialization), QString::number(r.experience), QString::fromStdString(joinSkills(r.skills)), QString::number(r.salary), QString::fromStdString(r.city)};
    for (int i = 0; i < values.size(); ++i) {
        auto* item = new QTableWidgetItem(values[i]); item->setToolTip(values[i]);
        if (i == 0 || i == 4 || i == 6) item->setTextAlignment(Qt::AlignCenter);
        if (i == 0) item->setData(Qt::UserRole, r.id);
        table->setItem(row, i, item);
    }
}
// сбрасывает границы, поля и направление сортировки
void RecordsPage::resetFilter() {
    specialization->clear(); city->clear(); minSalary->setValue(0); maxSalary->setValue(10000000); minExperience->setValue(0); sortField->setCurrentIndex(0); direction->setCurrentIndex(0);
}
// перечитывает данные с текущими фильтрами и сообщает число показанных записей
void RecordsPage::refresh() {
    try {
        if (!storage.exists()) { table->setRowCount(0); status->setText("Файл отсутствует. Нажмите «Создать файл»."); return; }
        Filter filter{specialization->text().trimmed().toStdString(), city->text().trimmed().toStdString(), minSalary->value(), maxSalary->value(), minExperience->value()};
        auto rows = service.view(storage, filter, static_cast<SortField>(sortField->currentIndex()), direction->currentIndex() == 0);
        showRows(rows);
        bool any = false; storage.visit([&](const Record&) { any = true; });
        status->setText(!any ? "Исходный файл пуст. Нажмите «Добавить», чтобы внести первую запись." : rows.empty() ? "Нет записей по заданному фильтру." : QString("Показано записей: %1").arg(static_cast<int>(rows.size())));
    } catch (const std::exception& e) { table->setRowCount(0); status->setText(QString("Ошибка чтения или фильтрации: %1").arg(errorText(e))); }
}
// получает ключ выделенной строки из Qt::UserRole и проверяет наличие выбора
int RecordsPage::selectedId() const {
    int row = table->currentRow();
    if (row < 0 || !table->item(row, 0)) throw std::invalid_argument("Выберите запись в таблице.");
    return table->item(row, 0)->data(Qt::UserRole).toInt();
}
// запрашивает подтверждение замены и предлагает заполнить первую карточку
void RecordsPage::createFile() {
    if (storage.exists() && QMessageBox::question(this, "Подтверждение", "Создать новый файл вместо существующего? Все его записи будут удалены.", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) { status->setText("Создание отменено."); return; }
    QMessageBox choice(QMessageBox::Question, "Создание файла", "Создать пустой файл или сразу ввести первую запись?", QMessageBox::NoButton, this);
    auto* empty = choice.addButton("Пустой файл", QMessageBox::AcceptRole);
    auto* first = choice.addButton("Ввести запись", QMessageBox::ActionRole);
    choice.addButton("Отмена", QMessageBox::RejectRole); choice.exec();
    if (choice.clickedButton() == first) {
        RecordDialog dialog(kind, std::nullopt, this);
        if (dialog.exec() != QDialog::Accepted) { status->setText("Создание отменено."); return; }
        storage.create(dialog.record());
    } else if (choice.clickedButton() == empty) storage.create();
    else { status->setText("Создание отменено."); return; }
    resetFilter(); refresh(); QMessageBox::information(this, "Готово", "Файл создан.");
}
// открывает форму и присваивает новой записи свободный ключ
void RecordsPage::addRecord() {
    if (!storage.exists()) throw std::runtime_error("Сначала создайте исходный файл.");
    RecordDialog dialog(kind, std::nullopt, this);
    if (dialog.exec() != QDialog::Accepted) { status->setText("Добавление отменено."); return; }
    auto value = dialog.record();
    value.id = storage.nextId();
    storage.add(value); resetFilter(); refresh(); QMessageBox::information(this, "Готово", "Запись добавлена.");
}
// загружает выбранную карточку и сохраняет правки после подтверждения
void RecordsPage::editRecord() {
    int id = selectedId(); auto record = storage.find(id);
    if (!record) throw std::runtime_error("Запись не найдена в файле.");
    RecordDialog dialog(kind, record, this);
    if (dialog.exec() != QDialog::Accepted || QMessageBox::question(this, "Подтверждение", "Сохранить изменения выбранной записи?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) { status->setText("Изменение отменено."); return; }
    storage.update(id, dialog.record()); resetFilter(); refresh(); QMessageBox::information(this, "Готово", "Запись изменена.");
}
// показывает название выбранной записи и запрашивает подтверждение удаления
void RecordsPage::deleteRecord() {
    int id = selectedId();
    if (QMessageBox::question(this, "Подтверждение", QString("Удалить выбранную запись «%1»?").arg(table->item(table->currentRow(), 1)->text()), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) { status->setText("Удаление отменено."); return; }
    storage.remove(id); refresh(); QMessageBox::information(this, "Готово", "Запись удалена.");
}
// сравнивает ФИО или организацию с ключом и по одному выводит все совпадения
void RecordsPage::search() {
    const auto key = searchName->text().trimmed().toStdString();
    if (key.empty()) throw std::invalid_argument("Заполните поле поиска.");
    table->setRowCount(0);
    try {
        storage.visit([&](const Record& r) { if (r.name == key) appendRow(r); });
    } catch (...) {
        table->setRowCount(0);
        status->setText("Поиск не завершён.");
        throw;
    }
    status->setText(table->rowCount() ? QString("Найдено записей: %1. Для возврата нажмите «Обновить».").arg(table->rowCount()) : "Совпадений нет. Проверьте регистр и полное название.");
}
