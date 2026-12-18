#include <QtTest>
#include <QTemporaryDir>
#include "db/DatabaseManager.h"
#include "db/UserRepository.h"

class MigrationTests : public QObject {
    Q_OBJECT
private slots:
    void testBackupAndRestore() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString dbPath = dir.filePath("main.db");
        const QString backupPath = dir.filePath("backup.db");

        QVERIFY(DatabaseManager::init(dbPath));
        QVERIFY(DatabaseManager::currentSchemaVersion() >= 1);

        QString err;
        QVERIFY(UserRepository::createUser("temp_user", "TempPass1!", "Faculty", "CS", -1, err));
        QVERIFY(DatabaseManager::backupDatabase(backupPath, err));
        QVERIFY(QFileInfo::exists(backupPath));

        UserAccount u;
        QVERIFY(UserRepository::authenticateUser("temp_user", "TempPass1!", u));
        QVERIFY(UserRepository::createUser("after_backup", "TempPass2!", "Faculty", "CS", -1, err));

        QVERIFY(DatabaseManager::restoreDatabase(backupPath, err));
        QVERIFY(UserRepository::authenticateUser("temp_user", "TempPass1!", u));
        QVERIFY(!UserRepository::authenticateUser("after_backup", "TempPass2!", u));

        DatabaseManager::close();
    }
};

QTEST_MAIN(MigrationTests)
#include "test_migrations.moc"
