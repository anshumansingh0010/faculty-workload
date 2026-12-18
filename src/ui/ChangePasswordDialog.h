#ifndef CHANGEPASSWORDDIALOG_H
#define CHANGEPASSWORDDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>

class ChangePasswordDialog : public QDialog {
    Q_OBJECT
public:
    explicit ChangePasswordDialog(int userId, const QString &username, QWidget *parent = nullptr);

private slots:
    void onSave();

private:
    int m_userId;
    QString m_username;
    QLineEdit *currentPwdEdit;
    QLineEdit *newPwdEdit;
    QLineEdit *confirmPwdEdit;
    QLabel *errorLabel;
};

#endif // CHANGEPASSWORDDIALOG_H
