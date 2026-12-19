#ifndef LOGINVIEW_H
#define LOGINVIEW_H

#include "models/Models.h"
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QWidget>

class LoginView : public QWidget {
    Q_OBJECT

public:
    explicit LoginView(QWidget *parent = nullptr);
    void resetForm();

signals:
    void authenticated(const UserAccount &user);

private slots:
    void handleLogin();
    void fillAdminDemo();
    void fillHodDemo();
    void fillFacultyDemo();

private:
    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QCheckBox *showPasswordCheck;
    QLabel *errorLabel;
};

#endif // LOGINVIEW_H
