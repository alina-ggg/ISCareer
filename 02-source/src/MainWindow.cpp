#include "AppStyle.h"
#include "UiErrors.h"
#include "MainWindow.h"
#include "RecordsPage.h"
#include "Validation.h"
#include <QStackedWidget>
#include <QButtonGroup>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>
#include <QStringList>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QComboBox>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <stdexcept>
namespace {
// создаёт таблицу с указанными заголовками без прямой правки ячеек
QTableWidget* makeTable(QWidget* parent, const QStringList& headers) {
    auto* table = new QTableWidget(0, headers.size(), parent);
    table->setHorizontalHeaderLabels(headers); table->setAlternatingRowColors(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    formatTable(table);
    return table;
}
// вставляет значения и подсказки в строку результата
void addRow(QTableWidget* table, const QStringList& values) {
    int row = table->rowCount(); table->insertRow(row);
    for (int i = 0; i < values.size(); ++i) { auto* item = new QTableWidgetItem(values[i]); item->setToolTip(values[i]); table->setItem(row, i, item); }
}
// преобразует строку C++ в строку Qt
QString text(const std::string& value) { return QString::fromStdString(value); }
// соединяет названия критериев для вывода или возвращает тире
QString join(const std::vector<std::string>& values) {
    QStringList list; for (const auto& value : values) list << text(value); return list.isEmpty() ? "—" : list.join(", ");
}
}
// связывает четыре раздела с меню и обновляет список резюме при переходе к подбору
MainWindow::MainWindow(const std::filesystem::path& directory)
    : resumes(directory / "resumes.dat", RecordKind::Resume), vacancies(directory / "vacancies.dat", RecordKind::Vacancy), selected(directory / "selected_vacancies.dat", RecordKind::Selected) {
    setWindowTitle("ISCareer — резюме и вакансии специалистов по ИБ"); resize(1360, 840); setMinimumSize(1000, 640);
    auto* central = new QWidget(this); setCentralWidget(central);
    auto* shell = new QHBoxLayout(central); shell->setContentsMargins(0, 0, 0, 0); shell->setSpacing(0);
    auto* navigation = new QWidget(central); navigation->setObjectName("navigation"); navigation->setFixedWidth(212);
    auto* nav = new QVBoxLayout(navigation); nav->setContentsMargins(14, 22, 14, 18); nav->setSpacing(8);
    auto* brand = new QLabel("ISCareer", navigation); brand->setProperty("role", "brand"); nav->addWidget(brand);
    auto* sub = new QLabel("Кадры / защита информации", navigation); sub->setProperty("role", "navCaption"); sub->setWordWrap(true); nav->addWidget(sub);
    nav->addSpacing(24);
    auto* navTitle = new QLabel("РАБОЧИЕ РАЗДЕЛЫ", navigation); navTitle->setProperty("role", "navCaption"); nav->addWidget(navTitle);
    auto* tabs = new QStackedWidget(central);
    shell->addWidget(navigation); shell->addWidget(tabs, 1);
    tabs->addWidget(new RecordsPage(resumes, RecordKind::Resume, tabs));
    tabs->addWidget(new RecordsPage(vacancies, RecordKind::Vacancy, tabs));
    auto* matchPage = new QWidget(tabs); auto* layout = new QVBoxLayout(matchPage);
    layout->setContentsMargins(18, 16, 18, 16); layout->setSpacing(12);
    auto* title = new QLabel("Подбор подходящих вакансий", matchPage); title->setProperty("role", "heading"); layout->addWidget(title);
    auto* hint = new QLabel("Выберите резюме. Проверяются пять условий: специализация, опыт, навыки, зарплата и город. Каждое даёт 20%.", matchPage);
    hint->setWordWrap(true); layout->addWidget(hint);
    auto* controls = new QGridLayout; layout->addLayout(controls);
    profiles = new QComboBox(matchPage);
    profiles->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    connect(profiles, &QComboBox::currentIndexChanged, this, [this](int) { matches->setRowCount(0); matchStatus->setText("Для расчёта нажмите «Подобрать вакансии»."); });
    controls->addWidget(new QLabel("Резюме", matchPage), 0, 0); controls->addWidget(profiles, 0, 1, 1, 2);
    auto* pick = new QPushButton("Подобрать вакансии", matchPage); controls->addWidget(pick, 1, 0); pick->setProperty("role", "primary");
    auto* create = new QPushButton("Сформировать второй файл (≥ 80%)", matchPage); controls->addWidget(create, 1, 1); controls->setColumnStretch(2, 1);
    matches = makeTable(matchPage, {"№", "Организация", "Должность", "Зарплата, руб.", "Соответствие", "Выполнено", "Не выполнено", "Недостающие навыки"}); layout->addWidget(matches, 1);
    const int matchWidths[] = {44, 136, 115, 124, 124, 165, 140, 158};
    for (int i = 0; i < 8; ++i) matches->setColumnWidth(i, matchWidths[i]);
    matches->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
    matches->setWordWrap(true);
    matches->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    matches->verticalHeader()->setMinimumSectionSize(46);
    matchStatus = new QLabel("Выберите резюме из списка.", matchPage); matchStatus->setProperty("role", "status"); matchStatus->setWordWrap(true); layout->addWidget(matchStatus);
    tabs->addWidget(matchPage);
    auto* secondPage = new QWidget(tabs); auto* secondLayout = new QVBoxLayout(secondPage);
    secondLayout->setContentsMargins(18, 16, 18, 16); secondLayout->setSpacing(12);
    auto* secondTitle = new QLabel("Отобранные вакансии", secondPage); secondTitle->setProperty("role", "heading"); secondLayout->addWidget(secondTitle);
    auto* view = new QPushButton("Просмотреть второй файл", secondPage); view->setProperty("role", "primary"); secondLayout->addWidget(view, 0, Qt::AlignLeft);
    selectedTable = makeTable(secondPage, {"№", "Организация", "Должность", "Специализация", "Опыт, лет", "Навыки", "Зарплата, руб.", "Город"}); secondLayout->addWidget(selectedTable, 1);
    const int selectedWidths[] = {46, 150, 170, 170, 95, 180, 135, 120};
    for (int i = 0; i < 8; ++i) selectedTable->setColumnWidth(i, selectedWidths[i]);
    selectedTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    selectedStatus = new QLabel("Файл открывается заново при нажатии кнопки. Это снимок результатов последнего отбора.", secondPage); selectedStatus->setProperty("role", "status"); selectedStatus->setWordWrap(true); secondLayout->addWidget(selectedStatus);
    tabs->addWidget(secondPage);
    connect(pick, &QPushButton::clicked, this, [this] { run([&] { match(); }); });
    connect(create, &QPushButton::clicked, this, [this] { run([&] { generate(); }); });
    connect(view, &QPushButton::clicked, this, [this] { run([&] { viewSelected(); }); });
    auto* menu = menuBar()->addMenu("Файл"); auto* exit = menu->addAction("Выход"); connect(exit, &QAction::triggered, this, &QWidget::close);
    auto* operations = menuBar()->addMenu("Операции");
    const QStringList names = {"Резюме", "Вакансии", "Подбор вакансий", "Второй файл"};
    auto* group = new QButtonGroup(navigation);
    for (int i = 0; i < names.size(); ++i) {
        auto* button = new QPushButton(QString("%1   %2").arg(i + 1, 2, 10, QChar('0')).arg(names[i]), navigation);
        button->setProperty("role", "nav"); button->setCheckable(true); group->addButton(button, i); nav->addWidget(button);
        connect(button, &QPushButton::clicked, this, [tabs, i] { tabs->setCurrentIndex(i); });
        auto* action = operations->addAction(names[i]); connect(action, &QAction::triggered, this, [tabs, i] { tabs->setCurrentIndex(i); });
    }
    group->button(0)->setChecked(true);
    connect(tabs, &QStackedWidget::currentChanged, this, [group](int index) { if (auto* button = group->button(index)) button->setChecked(true); });
    connect(tabs, &QStackedWidget::currentChanged, this, [this](int index) {
        if (index != 2) return;
        profiles->clear();
        matchStatus->setText("Сначала добавьте резюме.");
        run([this] {
            if (!resumes.exists()) return;
            try {
                resumes.visit([this](const Record& r) {
                    profiles->addItem(QString("%1. %2 · %3 · %4").arg(profiles->count() + 1).arg(text(r.name), text(r.specialization), text(r.city)), r.id);
                });
            } catch (...) { profiles->clear(); throw; }
        });
    });
    nav->addStretch();
    auto* local = new QLabel("Локальный режим\nДанные хранятся на ПК", navigation); local->setProperty("role", "navCaption"); nav->addWidget(local);
    auto* quit = new QPushButton("Выйти из программы", navigation); quit->setProperty("role", "nav"); nav->addWidget(quit);
    connect(quit, &QPushButton::clicked, this, &QWidget::close);
}
// выполняет обработчик команды и показывает сообщение при исключении
void MainWindow::run(const std::function<void()>& operation) {
    try { operation(); } catch (const std::exception& e) { QMessageBox::warning(this, "Операция не выполнена", errorText(e)); }
}
// извлекает выбранное резюме по скрытому ключу из списка
Record MainWindow::chosenResume() const {
    if (profiles->currentIndex() < 0) throw std::runtime_error("Сначала добавьте резюме.");
    auto resume = resumes.find(profiles->currentData().toInt());
    if (!resume) throw std::runtime_error("Выбранное резюме не найдено.");
    return *resume;
}
// запускает расчёт и выводит проценты, причины и недостающие навыки
void MainWindow::match() {
    matches->setRowCount(0); matchStatus->setText("Подбор не завершён.");
    auto resume = chosenResume(); auto results = matcher.match(resume, vacancies);
    for (const auto& result : results) {
        const auto& v = result.vacancy;
        addRow(matches, {QString::number(matches->rowCount() + 1), text(v.name), text(v.detail), QString::number(v.salary), QString::number(result.percent) + "%", join(result.passed), join(result.failed), text(joinSkills(result.missingSkills))});
        auto* progress = new QProgressBar(matches);
        progress->setRange(0, 100); progress->setValue(static_cast<int>(result.percent));
        matches->setCellWidget(matches->rowCount() - 1, 4, progress);
    }
    matchStatus->setText(QString("Резюме: %1. Проверено вакансий: %2.").arg(text(resume.name)).arg(static_cast<int>(results.size())));
}
// подтверждает замену выборки, запускает отбор и показывает число записей
void MainWindow::generate() {
    auto resume = chosenResume();
    if (selected.exists() && QMessageBox::question(this, "Подтверждение", "Заменить ранее сформированный второй файл?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) { matchStatus->setText("Формирование отменено."); return; }
    int count = matcher.select(resume, vacancies, selected);
    selectedTable->setRowCount(0); selectedStatus->setText("Файл обновлён. Нажмите «Просмотреть второй файл».");
    matchStatus->setText(QString("Второй файл сформирован. Отобрано записей: %1.").arg(count));
    QMessageBox::information(this, "Готово", matchStatus->text());
}
// заново читает файл результатов и очищает таблицу при ошибке
void MainWindow::viewSelected() {
    selectedTable->setRowCount(0); selectedStatus->setText("Просмотр не завершён.");
    try {
        selected.visit([&](const Record& r) {
            addRow(selectedTable, {QString::number(selectedTable->rowCount() + 1), text(r.name), text(r.detail), text(r.specialization), QString::number(r.experience), text(joinSkills(r.skills)), QString::number(r.salary), text(r.city)});
        });
    } catch (...) { selectedTable->setRowCount(0); throw; }
    selectedStatus->setText(selectedTable->rowCount() == 0 ? "Второй файл пуст: подходящих записей нет." : QString("Прочитано записей из второго файла: %1.").arg(selectedTable->rowCount()));
}
