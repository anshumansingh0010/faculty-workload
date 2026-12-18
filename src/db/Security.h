#ifndef SECURITY_H
#define SECURITY_H

#include <QString>

class Security {
public:
    static constexpr int kDefaultIterations = 100000;

    static QString hashPassword(const QString &password, int iterations = kDefaultIterations);
    static bool verifyPassword(const QString &password,
                               const QString &storedHash,
                               const QString &legacySalt,
                               bool &needsRehash);

    static bool validatePasswordPolicy(const QString &password, QString &errorMsg);
};

#endif // SECURITY_H
