#pragma once
#include "Records.h"
#include <QDialog>
#include <optional>
class QLineEdit;
class QSpinBox;
// подбирает подписи полей по виду записи и заполняет форму при изменении
class RecordDialog : public QDialog {
    QLineEdit *name, *detail, *specialization, *skills, *city;
    QSpinBox *experience, *salary;
    Record result;
    void save();
public:
    RecordDialog(RecordKind kind, const std::optional<Record>& record, QWidget* parent = nullptr);
    // возвращает проверенные данные формы
    const Record& record() const { return result; }
};
