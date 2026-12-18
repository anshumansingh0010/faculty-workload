#include "UserRepository.h"
#include "AuditRepository.h"
#include "Security.h"

#include <QDateTime>
#include <QMap>
#include <QSqlQuery>
#include <QVariant>

namespace {
struct LoginAttemptState {
    int failures = 0;
    qint64 lockedUntilEpoch = 0;
};
QMap<QString, LoginAttemptState> s_loginAttempts;
constexpr int kMaxFailedAttempts = 5;
constexpr qint64 kLockoutSeconds = 30;
} // namespace

void UserRepository::clearLoginRateLimits() {
    s_loginAttempts.clear();
}

bool UserRepository::authenticateUser(const QString &username, const QString &password, UserAccount &outUser) {
    QString ignored;
    return authenticateUser(username, password, outUser, ignored);
}

bool UserRepository::authenticateUser(const QString &username, const QString &password,
                                      UserAccount &outUser, QString &errorMsg) {
    const QString key = username.trimmed().toLower();
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    auto &state = s_loginAttempts[key];
    if (state.lockedUntilEpoch > now) {
        const qint64 remaining = state.lockedUntilEpoch - now;
        errorMsg = QString("Too many failed login attempts. Try again in %1s.").arg(remaining);
        AuditRepository::logAudit(username.trimmed(), "Unknown", "LOGIN_LOCKED", errorMsg);
        return false;
    }

    QSqlQuery query;
    query.prepare(R"(
        SELECT u.id, u.username, u.password_hash, u.salt, u.role, u.department, u.faculty_id, f.name
        FROM users u
        LEFT JOIN faculty f ON u.faculty_id = f.id
        WHERE LOWER(u.username) = LOWER(:uname)
    )");
    query.bindValue(":uname", username.trimmed());

    if (!query.exec() || !query.next()) {
        state.failures++;
        if (state.failures >= kMaxFailedAttempts) {
            state.lockedUntilEpoch = now + kLockoutSeconds;
            state.failures = 0;
        }
        errorMsg = "Invalid username or password.";
        AuditRepository::logAudit(username.trimmed(), "Unknown", "LOGIN_FAILED", "Invalid username attempt.");
        return false;
    }

    const int userId = query.value(0).toInt();
    const QString storedHash = query.value(2).toString();
    const QString legacySalt = query.value(3).toString();

    bool needsRehash = false;
    if (!Security::verifyPassword(password, storedHash, legacySalt, needsRehash)) {
        state.failures++;
        if (state.failures >= kMaxFailedAttempts) {
            state.lockedUntilEpoch = now + kLockoutSeconds;
            state.failures = 0;
            errorMsg = QString("Too many failed login attempts. Locked for %1s.").arg(kLockoutSeconds);
        } else {
            errorMsg = "Invalid username or password.";
        }
        AuditRepository::logAudit(username.trimmed(), query.value(4).toString(), "LOGIN_FAILED", "Incorrect password.");
        return false;
    }

    s_loginAttempts.remove(key);

    if (needsRehash) {
        QSqlQuery upgrade;
        upgrade.prepare("UPDATE users SET password_hash = :phash, salt = '' WHERE id = :id");
        upgrade.bindValue(":phash", Security::hashPassword(password));
        upgrade.bindValue(":id", userId);
        upgrade.exec();
    }

    outUser.id = userId;
    outUser.username = query.value(1).toString();
    outUser.role = query.value(4).toString();
    outUser.department = query.value(5).toString();
    outUser.facultyId = query.value(6).isNull() ? -1 : query.value(6).toInt();
    outUser.linkedFacultyName = query.value(7).toString();

    AuditRepository::logAudit(outUser.username, outUser.role, "LOGIN_SUCCESS", "User authenticated successfully.");
    return true;
}

bool UserRepository::createUser(const QString &username, const QString &password,
                                const QString &role, const QString &department,
                                int facultyId, QString &errorMsg,
                                bool enforcePolicy) {
    if (username.trimmed().isEmpty()) {
        errorMsg = "Username is required.";
        return false;
    }

    if (enforcePolicy) {
        if (!Security::validatePasswordPolicy(password, errorMsg)) {
            return false;
        }
    } else if (password.length() < 4) {
        errorMsg = "Password must be at least 4 characters.";
        return false;
    }

    const QString passHash = Security::hashPassword(password);

    QSqlQuery query;
    query.prepare(R"(
        INSERT INTO users (username, password_hash, salt, role, department, faculty_id)
        VALUES (:uname, :phash, '', :role, :dept, :fid)
    )");
    query.bindValue(":uname", username.trimmed());
    query.bindValue(":phash", passHash);
    query.bindValue(":role", role);
    query.bindValue(":dept", department);
    if (facultyId > 0) {
        query.bindValue(":fid", facultyId);
    } else {
        query.bindValue(":fid", QVariant());
    }

    if (!query.exec()) {
        errorMsg = "Username already exists or database constraint failed.";
        return false;
    }
    return true;
}

bool UserRepository::resetUserPassword(int userId, const QString &newPassword, QString &errorMsg) {
    if (!Security::validatePasswordPolicy(newPassword, errorMsg)) {
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE users SET password_hash = :phash, salt = '' WHERE id = :id");
    query.bindValue(":phash", Security::hashPassword(newPassword));
    query.bindValue(":id", userId);
    if (!query.exec()) {
        errorMsg = "Failed to update password.";
        return false;
    }
    return true;
}

bool UserRepository::changeOwnPassword(int userId, const QString &currentPassword,
                                       const QString &newPassword, QString &errorMsg) {
    QSqlQuery query;
    query.prepare("SELECT password_hash, salt FROM users WHERE id = :id");
    query.bindValue(":id", userId);
    if (!query.exec() || !query.next()) {
        errorMsg = "User account not found.";
        return false;
    }

    bool dummy = false;
    if (!Security::verifyPassword(currentPassword, query.value(0).toString(), query.value(1).toString(), dummy)) {
        errorMsg = "Current password is incorrect.";
        return false;
    }

    return resetUserPassword(userId, newPassword, errorMsg);
}

bool UserRepository::deleteUser(int userId, const UserAccount &actingUser, QString &errorMsg) {
    if (actingUser.role != "Admin") {
        errorMsg = "Only Administrators can delete user accounts.";
        return false;
    }
    if (userId == actingUser.id) {
        errorMsg = "You cannot delete your own active session account.";
        return false;
    }

    QSqlQuery query;
    query.prepare("DELETE FROM users WHERE id = :id");
    query.bindValue(":id", userId);
    if (!query.exec()) {
        errorMsg = "Database error while deleting user.";
        return false;
    }
    return true;
}

QList<UserAccount> UserRepository::getAllUsers() {
    QList<UserAccount> list;
    QSqlQuery query(R"(
        SELECT u.id, u.username, u.role, u.department, u.faculty_id, f.name
        FROM users u
        LEFT JOIN faculty f ON u.faculty_id = f.id
        ORDER BY u.role ASC, u.username ASC
    )");
    while (query.next()) {
        UserAccount u;
        u.id = query.value(0).toInt();
        u.username = query.value(1).toString();
        u.role = query.value(2).toString();
        u.department = query.value(3).toString();
        u.facultyId = query.value(4).isNull() ? -1 : query.value(4).toInt();
        u.linkedFacultyName = query.value(5).toString();
        list.append(u);
    }
    return list;
}
