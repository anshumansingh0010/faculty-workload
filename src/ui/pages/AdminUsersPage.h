#ifndef ADMINUSERSPAGE_H
#define ADMINUSERSPAGE_H

#include "models/Models.h"
#include <QComboBox>
#include <QLineEdit>
#include <QTableWidget>
#include <QWidget>

class AdminUsersPage : public QWidget {
    Q_OBJECT
public:
    explicit AdminUsersPage(const UserAccount &user, QWidget *parent = nullptr);
    void refresh(const QList<Faculty> &allFaculty);

signals:
    void dataChanged();

private slots:
    void onCreateUser();
    void onResetPassword();
    void onDeleteUser();
    void onBackupDatabase();
    void onRestoreDatabase();

private:
    UserAccount m_user;
    QLineEdit *newUsernameEdit;
    QLineEdit *newPasswordEdit;
    QComboBox *newRoleCombo;
    QComboBox *newUserDeptCombo;
    QComboBox *newUserFacultyCombo;
    QTableWidget *usersTable;
};

#endif // ADMINUSERSPAGE_H
