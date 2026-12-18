#include "AdminUsersPage.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"
#include "db/DatabaseManager.h"
#include "db/UserRepository.h"

#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

AdminUsersPage::AdminUsersPage(const UserAccount &user, QWidget *parent)
    : QWidget(parent), m_user(user) {
    auto *p4Layout = new QHBoxLayout(this);
    p4Layout->setContentsMargins(0, 0, 0, 0);
    p4Layout->setSpacing(12);

    auto *userFormGroup = new QGroupBox("Create RBAC User Account");
    userFormGroup->setFixedWidth(330);
    auto *uForm = new QFormLayout(userFormGroup);

    newUsernameEdit = new QLineEdit();
    newUsernameEdit->setPlaceholderText("e.g., hod_ece or prof_verma");

    newPasswordEdit = new QLineEdit();
    newPasswordEdit->setPlaceholderText("Min 8 chars (letter + digit/symbol)");
    newPasswordEdit->setEchoMode(QLineEdit::Password);

    newRoleCombo = new QComboBox();
    newRoleCombo->addItems({"Faculty", "HOD", "Admin"});

    newUserDeptCombo = new QComboBox();
    newUserDeptCombo->setEditable(true);

    newUserFacultyCombo = new QComboBox();

    auto *createUserBtn = new QPushButton("Create User Account");
    createUserBtn->setProperty("class", "PrimaryBtn");

    uForm->addRow("Username:", newUsernameEdit);
    uForm->addRow("Password:", newPasswordEdit);
    uForm->addRow("Access Role:", newRoleCombo);
    uForm->addRow("HOD Dept:", newUserDeptCombo);
    uForm->addRow("Link Faculty:", newUserFacultyCombo);
    uForm->addRow(createUserBtn);

    auto *p4Right = new QVBoxLayout();
    usersTable = new QTableWidget();
    usersTable->setColumnCount(5);
    usersTable->setHorizontalHeaderLabels({
        "User ID", "Username", "Role", "Scoped Department", "Linked Faculty Profile"
    });
    usersTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    usersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    usersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    usersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *userBtnRow = new QHBoxLayout();
    auto *resetPwdBtn = new QPushButton("Reset Password");
    resetPwdBtn->setProperty("class", "SecondaryBtn");
    auto *delUserBtn = new QPushButton("Delete User");
    delUserBtn->setProperty("class", "DangerBtn");
    auto *backupDbBtn = new QPushButton("Backup DB...");
    backupDbBtn->setProperty("class", "SecondaryBtn");
    auto *restoreDbBtn = new QPushButton("Restore DB...");
    restoreDbBtn->setProperty("class", "DangerBtn");

    userBtnRow->addWidget(resetPwdBtn);
    userBtnRow->addWidget(delUserBtn);
    userBtnRow->addStretch();
    userBtnRow->addWidget(backupDbBtn);
    userBtnRow->addWidget(restoreDbBtn);

    p4Right->addWidget(usersTable);
    p4Right->addLayout(userBtnRow);

    p4Layout->addWidget(userFormGroup);
    p4Layout->addLayout(p4Right, 1);

    connect(createUserBtn, &QPushButton::clicked, this, &AdminUsersPage::onCreateUser);
    connect(resetPwdBtn, &QPushButton::clicked, this, &AdminUsersPage::onResetPassword);
    connect(delUserBtn, &QPushButton::clicked, this, &AdminUsersPage::onDeleteUser);
    connect(backupDbBtn, &QPushButton::clicked, this, &AdminUsersPage::onBackupDatabase);
    connect(restoreDbBtn, &QPushButton::clicked, this, &AdminUsersPage::onRestoreDatabase);
}

void AdminUsersPage::refresh(const QList<Faculty> &allFaculty) {
    const QString prevDept = newUserDeptCombo->currentText();
    newUserDeptCombo->blockSignals(true);
    newUserDeptCombo->clear();
    for (const auto &d : CatalogRepository::getDepartments()) {
        newUserDeptCombo->addItem(d.name);
    }
    if (!prevDept.isEmpty()) newUserDeptCombo->setCurrentText(prevDept);
    newUserDeptCombo->blockSignals(false);

    const int prev = newUserFacultyCombo->currentData().toInt();
    newUserFacultyCombo->blockSignals(true);
    newUserFacultyCombo->clear();
    for (const auto &f : allFaculty) {
        newUserFacultyCombo->addItem(QString("%1 (%2)").arg(f.name, f.department), f.id);
    }
    const int idx = newUserFacultyCombo->findData(prev);
    if (idx >= 0) newUserFacultyCombo->setCurrentIndex(idx);
    newUserFacultyCombo->blockSignals(false);

    const auto users = UserRepository::getAllUsers();
    usersTable->setRowCount(users.size());

    for (int i = 0; i < users.size(); ++i) {
        const auto &u = users[i];
        usersTable->setItem(i, 0, new QTableWidgetItem(QString::number(u.id)));
        usersTable->setItem(i, 1, new QTableWidgetItem(u.username));
        usersTable->setItem(i, 2, new QTableWidgetItem(u.role));
        usersTable->setItem(i, 3, new QTableWidgetItem(u.department));
        usersTable->setItem(i, 4, new QTableWidgetItem(
            u.linkedFacultyName.isEmpty() ? "-" : u.linkedFacultyName
        ));
    }
}

void AdminUsersPage::onCreateUser() {
    const QString uname = newUsernameEdit->text().trimmed();
    const QString pwd = newPasswordEdit->text();
    const QString role = newRoleCombo->currentText();
    const QString dept = (role == "HOD") ? newUserDeptCombo->currentText().trimmed() : "All Departments";
    const int linkedFid = (role == "Faculty") ? newUserFacultyCombo->currentData().toInt() : -1;

    QString err;
    if (UserRepository::createUser(uname, pwd, role, dept, linkedFid, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "CREATE_USER",
                                  QString("Created user '%1' with role %2").arg(uname, role));
        newUsernameEdit->clear();
        newPasswordEdit->clear();
        emit dataChanged();
        QMessageBox::information(this, "User Created", "New RBAC account created successfully.");
    } else {
        QMessageBox::warning(this, "Creation Failed", err);
    }
}

void AdminUsersPage::onResetPassword() {
    const int row = usersTable->currentRow();
    if (row < 0) return;
    const int userId = usersTable->item(row, 0)->text().toInt();
    const QString uname = usersTable->item(row, 1)->text();

    bool ok = false;
    const QString newPwd = QInputDialog::getText(this, "Reset Password",
                                                 QString("Enter new password for '%1' (min 8 chars, letter + digit/symbol):").arg(uname),
                                                 QLineEdit::Password, "", &ok);
    if (!ok) return;

    QString err;
    if (UserRepository::resetUserPassword(userId, newPwd, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "RESET_PASSWORD", "Reset password for @" + uname);
        QMessageBox::information(this, "Password Updated", "Password has been reset.");
    } else {
        QMessageBox::warning(this, "Weak Password", err);
    }
}

void AdminUsersPage::onDeleteUser() {
    const int row = usersTable->currentRow();
    if (row < 0) return;
    const int userId = usersTable->item(row, 0)->text().toInt();
    const QString uname = usersTable->item(row, 1)->text();

    if (QMessageBox::question(this, "Confirm Delete", "Delete user @" + uname + "?") == QMessageBox::Yes) {
        QString err;
        if (UserRepository::deleteUser(userId, m_user, err)) {
            AuditRepository::logAudit(m_user.username, m_user.role, "DELETE_USER", "Deleted user @" + uname);
            emit dataChanged();
        } else {
            QMessageBox::warning(this, "Blocked", err);
        }
    }
}

void AdminUsersPage::onBackupDatabase() {
    const QString dest = QFileDialog::getSaveFileName(
        this, "Backup SQLite Database", "faculty_workload_backup.db", "SQLite Database (*.db)"
    );
    if (dest.isEmpty()) return;

    QString err;
    if (DatabaseManager::backupDatabase(dest, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "DB_BACKUP", "Backed up database to " + dest);
        QMessageBox::information(this, "Backup Complete", "Database snapshot saved successfully.");
    } else {
        QMessageBox::critical(this, "Backup Failed", err);
    }
}

void AdminUsersPage::onRestoreDatabase() {
    const QString src = QFileDialog::getOpenFileName(
        this, "Restore SQLite Database", QString(), "SQLite Database (*.db);;All Files (*)"
    );
    if (src.isEmpty()) return;

    if (QMessageBox::warning(this, "Confirm Restore",
                             "Restoring will replace the current database with the selected backup. Continue?",
                             QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    QString err;
    if (DatabaseManager::restoreDatabase(src, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "DB_RESTORE", "Restored database from " + src);
        emit dataChanged();
        QMessageBox::information(this, "Restore Complete", "Database restored successfully.");
    } else {
        QMessageBox::critical(this, "Restore Failed", err);
    }
}
