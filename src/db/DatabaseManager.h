#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QSqlDatabase>

class DatabaseManager {
public:
    static bool init(const QString &customDbPath = QString());
    static bool initInMemory();
    static void close();

    static QSqlDatabase database();
    static QString databasePath();
    static QString resolveDefaultDbPath();
    static int currentSchemaVersion();

    static bool backupDatabase(const QString &destPath, QString &errorMsg);
    static bool restoreDatabase(const QString &srcPath, QString &errorMsg);
    static void loadSampleData();

private:
    static bool openAndMigrate(const QString &dbPath, bool isMemory);
    static bool ensureMigrationTable();
    static bool runMigrations();
    static bool applyMigration1_Baseline();
    static bool applyMigration2_CatalogsAndAdjustments();
    static void seedInitialDataIfEmpty();

    static QString s_dbPath;
    static bool s_isMemory;
};

#endif // DATABASEMANAGER_H
