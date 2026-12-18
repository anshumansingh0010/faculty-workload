#ifndef USERREPOSITORY_H
#define USERREPOSITORY_H

#include "models/Models.h"
#include <QList>
#include <QString>

class UserRepository {
public:
    static bool authenticateUser(const QString &username, const QString &password, UserAccount &outUser);
    static bool authenticateUser(const QString &username, const QString &password,
                                 UserAccount &outUser, QString &errorMsg);
    static void clearLoginRateLimits();
    static bool createUser(const QString &username, const QString &password,
                           const QString &role, const QString &department,
                           int facultyId, QString &errorMsg,
                           bool enforcePolicy = true);
    static bool resetUserPassword(int userId, const QString &newPassword, QString &errorMsg);
    static bool changeOwnPassword(int userId, const QString &currentPassword,
                                  const QString &newPassword, QString &errorMsg);
    static bool deleteUser(int userId, const UserAccount &actingUser, QString &errorMsg);
    static QList<UserAccount> getAllUsers();
};

#endif // USERREPOSITORY_H
