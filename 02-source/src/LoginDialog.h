#pragma once
#include "AuthManager.h"
#include <QDialog>
class QLineEdit;
// строит форму входа и добавляет повтор пароля при первом запуске
class LoginDialog : public QDialog {
    const AuthManager& auth;
    bool setupMode;
    QLineEdit *login, *password, *confirmation;
    void submit();
public:
    LoginDialog(const AuthManager& manager, bool firstRun, QWidget* parent = nullptr);
};
