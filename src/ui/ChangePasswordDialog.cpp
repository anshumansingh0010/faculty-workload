#include "ChangePasswordDialog.h"
#include "db/AuditRepository.h"
#include "db/UserRepository.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QVBoxLayout>

ChangePasswordDialog::ChangePasswordDialog(int userId, const QString &username, QWidget *parent)
    : QDialog(parent), m_userId(userId), m_username(username) {
    setWindowTitle("Change Password — @" + username);
    setMinimumWidth(360);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    currentPwdEdit = new QLineEdit();
    currentPwdEdit->setEchoMode(QLineEdit::Password);

    newPwdEdit = new QLineEdit();
    newPwdEdit->setEchoMode(QLineEdit::Password);
    newPwdEdit->setPlaceholderText("Min 8 chars, letter + number/symbol");

    confirmPwdEdit = new QLineEdit();
    confirmPwdEdit->setEchoMode(QLineEdit::Password);

    errorLabel = new QLabel();
    errorLabel->setStyleSheet("color: #DC2626; font-size: 12px;");
    errorLabel->setWordWrap(true);
    errorLabel->hide();

    form->addRow("Current Password:", currentPwdEdit);
    form->addRow("New Password:", newPwdEdit);
    form->addRow("Confirm Password:", confirmPwdEdit);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, this, &ChangePasswordDialog::onSave);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addLayout(form);
    layout->addWidget(errorLabel);
    layout->addWidget(btns);
}

void ChangePasswordDialog::onSave() {
    const QString cur = currentPwdEdit->text();
    const QString next = newPwdEdit->text();
    const QString confirm = confirmPwdEdit->text();

    if (next != confirm) {
        errorLabel->setText("New password and confirmation do not match.");
        errorLabel->show();
        return;
    }

    QString err;
    if (UserRepository::changeOwnPassword(m_userId, cur, next, err)) {
        AuditRepository::logAudit(m_username, "Self", "CHANGE_PASSWORD", "User changed own password.");
        QMessageBox::information(this, "Password Updated", "Your password has been updated.");
        accept();
    } else {
        errorLabel->setText(err);
        errorLabel->show();
    }
}
