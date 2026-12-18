#include <QtTest>
#include <QCryptographicHash>
#include <QSqlQuery>
#include "db/DatabaseManager.h"
#include "db/Security.h"
#include "db/UserRepository.h"

class SecurityTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY(DatabaseManager::initInMemory());
    }

    void cleanupTestCase() {
        DatabaseManager::close();
    }

    void testPbkdf2HashAndVerify() {
        const QString h = Security::hashPassword("StrongPass123!");
        QVERIFY(h.startsWith("pbkdf2_sha256$100000$"));

        bool needsRehash = true;
        QVERIFY(Security::verifyPassword("StrongPass123!", h, "", needsRehash));
        QVERIFY(!needsRehash);

        QVERIFY(!Security::verifyPassword("WrongPass", h, "", needsRehash));
    }

    void testLegacySha256AutoUpgradeOnLogin() {
        const QString salt = "legacy1234567890";
        const QString legacyHash = QString(QCryptographicHash::hash((salt + "LegacyPass1").toUtf8(),
                                                                  QCryptographicHash::Sha256).toHex());
        QSqlQuery q;
        q.prepare("INSERT INTO users (username, password_hash, salt, role, department) "
                  "VALUES ('legacy_user', :h, :s, 'Admin', 'All Departments')");
        q.bindValue(":h", legacyHash);
        q.bindValue(":s", salt);
        QVERIFY(q.exec());

        UserAccount u;
        QVERIFY(UserRepository::authenticateUser("legacy_user", "LegacyPass1", u));

        QSqlQuery check("SELECT password_hash, salt FROM users WHERE username = 'legacy_user'");
        QVERIFY(check.next());
        QVERIFY(check.value(0).toString().startsWith("pbkdf2_sha256$"));
        QVERIFY(check.value(1).toString().isEmpty());
    }

    void testPasswordPolicyAndSelfChange() {
        QString err;
        QVERIFY(!Security::validatePasswordPolicy("short1", err));
        QVERIFY(!Security::validatePasswordPolicy("onlyletters", err));
        QVERIFY(!Security::validatePasswordPolicy("12345678", err));
        QVERIFY(Security::validatePasswordPolicy("ValidPass1", err));

        QVERIFY(!UserRepository::createUser("newuser", "weak", "Faculty", "CS", -1, err, true));
        QVERIFY(UserRepository::createUser("newuser", "StrongPass1", "Faculty", "CS", -1, err, true));

        UserAccount u;
        QVERIFY(UserRepository::authenticateUser("newuser", "StrongPass1", u));
        QVERIFY(!UserRepository::changeOwnPassword(u.id, "WrongCurr1", "NewStrong2", err));
        QVERIFY(UserRepository::changeOwnPassword(u.id, "StrongPass1", "NewStrong2", err));
        QVERIFY(UserRepository::authenticateUser("newuser", "NewStrong2", u));
    }

    void testLoginRateLimiting() {
        UserRepository::clearLoginRateLimits();
        UserAccount u;
        QString err;
        for (int i = 0; i < 5; ++i) {
            QVERIFY(!UserRepository::authenticateUser("admin", "badpass", u, err));
        }
        QVERIFY(err.contains("Locked", Qt::CaseInsensitive));
        // Even correct password is blocked during lockout
        QVERIFY(!UserRepository::authenticateUser("admin", "admin123", u, err));
        QVERIFY(err.contains("Too many failed", Qt::CaseInsensitive));
        UserRepository::clearLoginRateLimits();
    }
};

QTEST_MAIN(SecurityTests)
#include "test_security.moc"
