#include "UiErrors.h"
#include "RecordDialog.h"
#include "Validation.h"
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QLabel>
#include <exception>
// подбирает подписи полей по виду записи и заполняет форму при изменении
RecordDialog::RecordDialog(RecordKind kind, const std::optional<Record>& record, QWidget* parent) : QDialog(parent) {
    bool resume = kind == RecordKind::Resume;
    setWindowTitle(record ? "Изменение записи" : (resume ? "Новое резюме" : "Новая вакансия"));
    resize(650, 560);
    auto* layout = new QVBoxLayout(this); layout->setContentsMargins(26, 24, 26, 24); layout->setSpacing(14);
    auto* heading = new QLabel(windowTitle(), this); heading->setProperty("role", "heading"); layout->addWidget(heading);
    auto* form = new QFormLayout; form->setSpacing(12); form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    layout->addLayout(form);
    result.id = record ? record->id : 1;
    name = new QLineEdit(this); detail = new QLineEdit(this);
    specialization = new QLineEdit(this); skills = new QLineEdit(this); city = new QLineEdit(this);
    for (auto* field : {name, detail, specialization}) field->setMaxLength(256);
    city->setMaxLength(128); skills->setMaxLength(6500);
    experience = new QSpinBox(this); experience->setRange(0, 70); experience->setSuffix(" г.");
    salary = new QSpinBox(this); salary->setRange(0, 10000000); salary->setSuffix(" руб./мес.");
    specialization->setPlaceholderText("Например, Аналитик SOC");
    skills->setPlaceholderText("Linux; SIEM; TCP/IP");

    form->addRow(resume ? "ФИО" : "Организация", name);
    form->addRow(resume ? "Образование" : "Должность", detail);
    form->addRow("Специализация", specialization);
    form->addRow(resume ? "Опыт работы" : "Требуемый опыт", experience);
    form->addRow(resume ? "Навыки" : "Обязательные навыки", skills);
    form->addRow(resume ? "Ожидаемая зарплата" : "Зарплата", salary);
    form->addRow("Город", city);
    auto* hint = new QLabel("Навыки разделяйте точкой с запятой. Регистр учитывается.\nВсе поля обязательны, кроме списка навыков.", this);
    hint->setWordWrap(true); hint->setProperty("role", "muted"); layout->addWidget(hint);
    auto* buttons = new QDialogButtonBox(this);
    auto* saveButton = buttons->addButton("Сохранить", QDialogButtonBox::AcceptRole);
    saveButton->setProperty("role", "primary");
    buttons->addButton("Отмена", QDialogButtonBox::RejectRole);
    layout->addWidget(buttons);
    connect(saveButton, &QPushButton::clicked, this, &RecordDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    if (record) {

        name->setText(QString::fromStdString(record->name)); detail->setText(QString::fromStdString(record->detail));
        specialization->setText(QString::fromStdString(record->specialization));
        skills->setText(QString::fromStdString(joinSkills(record->skills)));
        experience->setValue(record->experience); salary->setValue(record->salary);
        city->setText(QString::fromStdString(record->city));
    }
}
// собирает поля, разбирает навыки и принимает форму после проверки
void RecordDialog::save() {
    try {
        result = {result.id, name->text().trimmed().toStdString(), detail->text().trimmed().toStdString(),
                  specialization->text().trimmed().toStdString(), experience->value(),
                  parseSkills(skills->text().toStdString()), salary->value(), city->text().trimmed().toStdString()};
        validate(result);
        accept();
    } catch (const std::exception& e) { QMessageBox::warning(this, "Ошибка ввода", errorText(e)); }
}
