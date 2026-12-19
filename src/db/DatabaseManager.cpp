#include "DatabaseManager.h"
#include "CatalogRepository.h"
#include "UserRepository.h"
#include "FacultyRepository.h"
#include "AssignmentRepository.h"
#include "RequestRepository.h"
#include "AuditRepository.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QDebug>

QString DatabaseManager::s_dbPath;
bool DatabaseManager::s_isMemory = false;

QString DatabaseManager::resolveDefaultDbPath() {
    const QString localV3 = QDir::current().filePath("faculty_workload_v3.db");
    if (QFileInfo::exists(localV3)) {
        return localV3;
    }

    QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (appDataDir.isEmpty()) {
        return localV3;
    }
    QDir().mkpath(appDataDir);
    return QDir(appDataDir).filePath("faculty_workload.db");
}

bool DatabaseManager::init(const QString &customDbPath) {
    const QString targetPath = customDbPath.isEmpty() ? resolveDefaultDbPath() : customDbPath;
    return openAndMigrate(targetPath, false);
}

bool DatabaseManager::initInMemory() {
    return openAndMigrate(":memory:", true);
}

void DatabaseManager::close() {
    const QString connName = QSqlDatabase::defaultConnection;
    if (QSqlDatabase::contains(connName)) {
        {
            QSqlDatabase db = QSqlDatabase::database(connName, false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(connName);
    }
    s_dbPath.clear();
    s_isMemory = false;
}

QSqlDatabase DatabaseManager::database() {
    return QSqlDatabase::database();
}

QString DatabaseManager::databasePath() {
    return s_dbPath;
}

int DatabaseManager::currentSchemaVersion() {
    QSqlQuery q("SELECT COALESCE(MAX(version), 0) FROM schema_migrations");
    if (q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

bool DatabaseManager::openAndMigrate(const QString &dbPath, bool isMemory) {
    if (QSqlDatabase::contains(QSqlDatabase::defaultConnection)) {
        QSqlDatabase existing = QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
        if (existing.isOpen() && s_dbPath == dbPath && s_isMemory == isMemory) {
            return true;
        }
        close();
    }

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(dbPath);

    if (!db.open()) {
        qCritical() << "Database connection failed:" << db.lastError().text();
        return false;
    }

    s_dbPath = dbPath;
    s_isMemory = isMemory;

    QSqlQuery pragmaQuery(db);
    pragmaQuery.exec("PRAGMA foreign_keys = ON;");
    if (!isMemory) {
        pragmaQuery.exec("PRAGMA journal_mode = WAL;");
    }

    if (!ensureMigrationTable() || !runMigrations()) {
        return false;
    }

    seedInitialDataIfEmpty();
    return true;
}

bool DatabaseManager::ensureMigrationTable() {
    QSqlQuery query;
    return query.exec(R"(
        CREATE TABLE IF NOT EXISTS schema_migrations (
            version INTEGER PRIMARY KEY,
            applied_at TEXT NOT NULL,
            description TEXT NOT NULL
        );
    )");
}

bool DatabaseManager::runMigrations() {
    const int ver = currentSchemaVersion();
    constexpr int targetVersion = 2;

    if (ver < targetVersion && !s_isMemory && QFileInfo::exists(s_dbPath) && QFileInfo(s_dbPath).size() > 0) {
        const QString backupPath = QString("%1.pre_v%2_%3.bak")
            .arg(s_dbPath)
            .arg(targetVersion)
            .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
        QString err;
        backupDatabase(backupPath, err);
    }

    if (ver < 1) {
        if (!applyMigration1_Baseline()) return false;
        QSqlQuery ins;
        ins.prepare("INSERT INTO schema_migrations (version, applied_at, description) VALUES (1, :ts, :desc)");
        ins.bindValue(":ts", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
        ins.bindValue(":desc", "Baseline v3/v4 schema");
        if (!ins.exec()) return false;
    }

    if (ver < 2) {
        if (!applyMigration2_CatalogsAndAdjustments()) return false;
        QSqlQuery ins;
        ins.prepare("INSERT INTO schema_migrations (version, applied_at, description) VALUES (2, :ts, :desc)");
        ins.bindValue(":ts", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
        ins.bindValue(":desc", "Dynamic academic catalogs and capacity-linked adjustment requests");
        if (!ins.exec()) return false;
    }

    return true;
}

bool DatabaseManager::applyMigration1_Baseline() {
    const QStringList ddlStatements = {
        R"(
        CREATE TABLE IF NOT EXISTS faculty (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            department TEXT NOT NULL,
            designation TEXT NOT NULL,
            max_hours REAL NOT NULL
        );
        )",
        R"(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT UNIQUE NOT NULL,
            password_hash TEXT NOT NULL,
            salt TEXT NOT NULL,
            role TEXT NOT NULL,
            department TEXT,
            faculty_id INTEGER,
            FOREIGN KEY (faculty_id) REFERENCES faculty(id) ON DELETE SET NULL
        );
        )",
        R"(
        CREATE TABLE IF NOT EXISTS assignments (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            faculty_id INTEGER NOT NULL,
            course_code TEXT NOT NULL,
            course_name TEXT NOT NULL,
            activity_type TEXT NOT NULL,
            weight_factor REAL NOT NULL,
            day_of_week TEXT NOT NULL,
            start_time TEXT NOT NULL,
            end_time TEXT NOT NULL,
            room TEXT NOT NULL,
            raw_hours REAL NOT NULL,
            effective_hours REAL NOT NULL,
            semester TEXT NOT NULL,
            FOREIGN KEY (faculty_id) REFERENCES faculty(id) ON DELETE CASCADE
        );
        )",
        R"(
        CREATE TABLE IF NOT EXISTS adjustment_requests (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            faculty_id INTEGER NOT NULL,
            request_type TEXT NOT NULL,
            requested_hours REAL NOT NULL,
            reason TEXT NOT NULL,
            status TEXT NOT NULL DEFAULT 'Pending',
            reviewed_by TEXT,
            created_at TEXT NOT NULL,
            FOREIGN KEY (faculty_id) REFERENCES faculty(id) ON DELETE CASCADE
        );
        )",
        R"(
        CREATE TABLE IF NOT EXISTS audit_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp TEXT NOT NULL,
            username TEXT NOT NULL,
            role TEXT NOT NULL,
            action TEXT NOT NULL,
            details TEXT NOT NULL
        );
        )"
    };

    QSqlQuery query;
    for (const QString &ddl : ddlStatements) {
        if (!query.exec(ddl)) {
            qCritical() << "Schema initialization error:" << query.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::applyMigration2_CatalogsAndAdjustments() {
    const QStringList ddlStatements = {
        R"(
        CREATE TABLE IF NOT EXISTS departments (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT UNIQUE NOT NULL,
            code TEXT NOT NULL DEFAULT ''
        );
        )",
        R"(
        CREATE TABLE IF NOT EXISTS semesters (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT UNIQUE NOT NULL,
            start_date TEXT NOT NULL DEFAULT '',
            end_date TEXT NOT NULL DEFAULT '',
            is_active INTEGER NOT NULL DEFAULT 1
        );
        )",
        R"(
        CREATE TABLE IF NOT EXISTS activity_types (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT UNIQUE NOT NULL,
            weight_factor REAL NOT NULL DEFAULT 1.0,
            color_hex TEXT NOT NULL DEFAULT '#DBEAFE'
        );
        )",
        R"(
        CREATE TABLE IF NOT EXISTS rooms (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT UNIQUE NOT NULL,
            building TEXT NOT NULL DEFAULT '',
            capacity INTEGER NOT NULL DEFAULT 60,
            room_type TEXT NOT NULL DEFAULT 'Lecture Hall',
            equipment TEXT NOT NULL DEFAULT ''
        );
        )",
        R"(
        CREATE TABLE IF NOT EXISTS courses (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            code TEXT UNIQUE NOT NULL,
            name TEXT NOT NULL,
            department TEXT NOT NULL,
            default_activity_type TEXT NOT NULL DEFAULT 'Lecture',
            default_hours REAL NOT NULL DEFAULT 3.0,
            expected_enrollment INTEGER NOT NULL DEFAULT 40,
            required_room_type TEXT NOT NULL DEFAULT 'Lecture Hall'
        );
        )"
    };

    QSqlQuery q;
    for (const QString &ddl : ddlStatements) {
        if (!q.exec(ddl)) {
            qCritical() << "Migration 2 DDL error:" << q.lastError().text();
            return false;
        }
    }

    // Add semester and impact_mode to adjustment_requests if missing
    bool hasSemester = false;
    bool hasImpactMode = false;
    if (q.exec("PRAGMA table_info(adjustment_requests)")) {
        while (q.next()) {
            const QString col = q.value(1).toString();
            if (col == "semester") hasSemester = true;
            if (col == "impact_mode") hasImpactMode = true;
        }
    }
    if (!hasSemester && !q.exec("ALTER TABLE adjustment_requests ADD COLUMN semester TEXT NOT NULL DEFAULT 'All Semesters'")) {
        return false;
    }
    if (!hasImpactMode && !q.exec("ALTER TABLE adjustment_requests ADD COLUMN impact_mode TEXT NOT NULL DEFAULT 'ReduceCapacity'")) {
        return false;
    }

    // Seed default catalog entries (idempotent via INSERT OR IGNORE)
    const QList<QPair<QString, QString>> defaultDepts = {
        {"Computer Science", "CS"},
        {"Electronics", "EC"},
        {"Mechanical", "ME"},
        {"Mathematics", "MA"},
        {"Physics", "PH"}
    };
    for (const auto &d : defaultDepts) {
        q.prepare("INSERT OR IGNORE INTO departments (name, code) VALUES (:n, :c)");
        q.bindValue(":n", d.first);
        q.bindValue(":c", d.second);
        q.exec();
    }
    q.exec("INSERT OR IGNORE INTO departments (name, code) SELECT DISTINCT department, UPPER(SUBSTR(department, 1, 2)) FROM faculty");

    const QStringList defaultSems = {"Fall 2026", "Spring 2027", "Summer 2027"};
    for (const QString &s : defaultSems) {
        q.prepare("INSERT OR IGNORE INTO semesters (name, is_active) VALUES (:n, 1)");
        q.bindValue(":n", s);
        q.exec();
    }
    q.exec("INSERT OR IGNORE INTO semesters (name, is_active) SELECT DISTINCT semester, 1 FROM assignments");

    struct ActSeed { QString name; double weight; QString color; };
    const QList<ActSeed> defaultActs = {
        {"Lecture", 1.0, "#DBEAFE"},
        {"Lab / Practical", 0.75, "#CCFBF1"},
        {"Admin / Research", 1.0, "#FEF3C7"}
    };
    for (const auto &a : defaultActs) {
        q.prepare("INSERT OR IGNORE INTO activity_types (name, weight_factor, color_hex) VALUES (:n, :w, :c)");
        q.bindValue(":n", a.name);
        q.bindValue(":w", a.weight);
        q.bindValue(":c", a.color);
        q.exec();
    }

    struct RoomSeed { QString name; QString building; int cap; QString type; QString equip; };
    const QList<RoomSeed> defaultRooms = {
        {"LH-101", "Main Block", 80, "Lecture Hall", "Projector, Audio"},
        {"LH-204", "Main Block", 70, "Lecture Hall", "Projector"},
        {"LH-301", "CS Block", 60, "Lecture Hall", "Smart Board"},
        {"LH-302", "CS Block", 60, "Lecture Hall", "Projector"},
        {"AI-Lab-2", "CS Block", 35, "Computer Lab", "GPU Workstations"},
        {"Sys-Lab-1", "CS Block", 40, "Computer Lab", "Linux Workstations"},
        {"Lab-4", "CS Block", 30, "Project Lab", "Workbenches"},
        {"Conf-Room-B", "Admin Block", 20, "Seminar Room", "Video Conferencing"},
        {"EC-102", "Electronics Block", 65, "Lecture Hall", "Projector"},
        {"DSP-Lab", "Electronics Block", 35, "Hardware Lab", "Oscilloscopes, DSP Kits"},
        {"Main-Hall-A", "Central Block", 120, "Auditorium", "Dual Projectors"},
        {"ME-201", "Mechanical Block", 65, "Lecture Hall", "Projector"}
    };
    for (const auto &r : defaultRooms) {
        q.prepare("INSERT OR IGNORE INTO rooms (name, building, capacity, room_type, equipment) VALUES (:n, :b, :c, :t, :eq)");
        q.bindValue(":n", r.name);
        q.bindValue(":b", r.building);
        q.bindValue(":c", r.cap);
        q.bindValue(":t", r.type);
        q.bindValue(":eq", r.equip);
        q.exec();
    }

    struct CourseSeed { QString code; QString name; QString dept; QString act; double hrs; int enroll; QString rtype; };
    const QList<CourseSeed> defaultCourses = {
        {"CS401", "Machine Learning", "Computer Science", "Lecture", 2.0, 60, "Lecture Hall"},
        {"CS401L", "Machine Learning Lab", "Computer Science", "Lab / Practical", 3.0, 30, "Computer Lab"},
        {"CS302", "Operating Systems", "Computer Science", "Lecture", 3.0, 60, "Lecture Hall"},
        {"CS302L", "OS Kernel Lab", "Computer Science", "Lab / Practical", 4.0, 35, "Computer Lab"},
        {"CS510", "Distributed Systems", "Computer Science", "Lecture", 3.0, 45, "Lecture Hall"},
        {"EC205", "Digital Signal Processing", "Electronics", "Lecture", 3.0, 55, "Lecture Hall"},
        {"MA102", "Linear Algebra & Matrices", "Mathematics", "Lecture", 3.0, 100, "Auditorium"},
        {"ME301", "Thermodynamics II", "Mechanical", "Lecture", 3.0, 55, "Lecture Hall"}
    };
    for (const auto &c : defaultCourses) {
        q.prepare("INSERT OR IGNORE INTO courses (code, name, department, default_activity_type, default_hours, expected_enrollment, required_room_type) "
                  "VALUES (:c, :n, :d, :a, :h, :e, :rt)");
        q.bindValue(":c", c.code);
        q.bindValue(":n", c.name);
        q.bindValue(":d", c.dept);
        q.bindValue(":a", c.act);
        q.bindValue(":h", c.hrs);
        q.bindValue(":e", c.enroll);
        q.bindValue(":rt", c.rtype);
        q.exec();
    }

    return true;
}

bool DatabaseManager::backupDatabase(const QString &destPath, QString &errorMsg) {
    if (s_isMemory) {
        errorMsg = "Cannot back up an in-memory database.";
        return false;
    }

    QFile::remove(destPath);
    QSqlQuery q;
    q.prepare("VACUUM INTO :dest");
    q.bindValue(":dest", destPath);
    if (!q.exec()) {
        if (!QFile::copy(s_dbPath, destPath)) {
            errorMsg = "Backup failed: " + q.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::restoreDatabase(const QString &srcPath, QString &errorMsg) {
    if (s_isMemory) {
        errorMsg = "Cannot restore over an in-memory database.";
        return false;
    }
    if (!QFileInfo::exists(srcPath)) {
        errorMsg = "Backup file does not exist.";
        return false;
    }

    // Validate backup file using a temporary connection
    const QString probeConn = "restore_probe_conn";
    bool valid = false;
    {
        QSqlDatabase probe = QSqlDatabase::addDatabase("QSQLITE", probeConn);
        probe.setDatabaseName(srcPath);
        if (probe.open()) {
            QSqlQuery q(probe);
            if (q.exec("SELECT COUNT(*) FROM users") && q.next()) {
                QSqlQuery q2(probe);
                if (q2.exec("SELECT COUNT(*) FROM faculty") && q2.next()) {
                    valid = true;
                }
            }
            probe.close();
        }
    }
    QSqlDatabase::removeDatabase(probeConn);

    if (!valid) {
        errorMsg = "Selected file is not a valid Faculty Workload ERP database backup.";
        return false;
    }

    const QString targetPath = s_dbPath;
    close();

    QFile::remove(targetPath + "-wal");
    QFile::remove(targetPath + "-shm");
    QFile::remove(targetPath);

    if (!QFile::copy(srcPath, targetPath)) {
        errorMsg = "Failed to copy backup file to active database path.";
        init(targetPath);
        return false;
    }

    if (!init(targetPath)) {
        errorMsg = "Failed to reopen restored database.";
        return false;
    }
    return true;
}

void DatabaseManager::loadSampleData() {
    seedInitialDataIfEmpty();
}

void DatabaseManager::seedInitialDataIfEmpty() {
    QSqlQuery checkUsers("SELECT COUNT(*) FROM users");
    if (checkUsers.next() && checkUsers.value(0).toInt() > 0) {
        return;
    }

    FacultyRepository::addFaculty("Dr. Ananya Sharma", "Computer Science", "Professor", 14.0);
    FacultyRepository::addFaculty("Prof. Rajesh Verma", "Computer Science", "Associate Professor", 16.0);
    FacultyRepository::addFaculty("Dr. Meera Nair", "Electronics", "Assistant Professor", 16.0);
    FacultyRepository::addFaculty("Dr. Vikram Singh", "Mathematics", "Professor", 12.0);
    FacultyRepository::addFaculty("Prof. Kavita Rao", "Mechanical", "Associate Professor", 15.0);

    const auto faculty = FacultyRepository::getFacultyList();
    int idAnanya = -1, idRajesh = -1, idMeera = -1, idVikram = -1, idKavita = -1;
    for (const auto &f : faculty) {
        if (f.name.contains("Ananya")) idAnanya = f.id;
        else if (f.name.contains("Rajesh")) idRajesh = f.id;
        else if (f.name.contains("Meera")) idMeera = f.id;
        else if (f.name.contains("Vikram")) idVikram = f.id;
        else if (f.name.contains("Kavita")) idKavita = f.id;
    }

    QString err;
    UserRepository::createUser("admin", "admin123", "Admin", "All Departments", -1, err, false);
    UserRepository::createUser("hod_cs", "hod123", "HOD", "Computer Science", -1, err, false);
    UserRepository::createUser("ananya", "fac123", "Faculty", "Computer Science", idAnanya, err, false);

    if (idAnanya != -1) {
        AssignmentRepository::addAssignment(idAnanya, "CS401", "Machine Learning", "Lecture", 1.0,
                                            "Monday", QTime(9, 0), QTime(11, 0), "LH-101", "Fall 2026");
        AssignmentRepository::addAssignment(idAnanya, "CS401L", "Machine Learning Lab", "Lab / Practical", 0.75,
                                            "Wednesday", QTime(14, 0), QTime(17, 0), "AI-Lab-2", "Fall 2026");
        AssignmentRepository::addAssignment(idAnanya, "CS-IQAC", "Curriculum & Accreditation", "Admin / Research", 1.0,
                                            "Friday", QTime(10, 0), QTime(12, 0), "Conf-Room-B", "Fall 2026");
    }

    if (idRajesh != -1) {
        AssignmentRepository::addAssignment(idRajesh, "CS302", "Operating Systems", "Lecture", 1.0,
                                            "Tuesday", QTime(9, 0), QTime(12, 0), "LH-204", "Fall 2026");
        AssignmentRepository::addAssignment(idRajesh, "CS302L", "OS Kernel Lab", "Lab / Practical", 0.75,
                                            "Thursday", QTime(13, 0), QTime(17, 0), "Sys-Lab-1", "Fall 2026");
        AssignmentRepository::addAssignment(idRajesh, "CS510", "Distributed Systems", "Lecture", 1.0,
                                            "Friday", QTime(9, 0), QTime(12, 0), "LH-301", "Fall 2026");
        AssignmentRepository::addAssignment(idRajesh, "CS512", "Cloud Architecture", "Lecture", 1.0,
                                            "Monday", QTime(13, 0), QTime(17, 0), "LH-302", "Fall 2026");
        AssignmentRepository::addAssignment(idRajesh, "CS-PROJ", "Capstone Supervision", "Admin / Research", 1.0,
                                            "Wednesday", QTime(10, 0), QTime(14, 0), "Lab-4", "Fall 2026");
    }

    if (idMeera != -1) {
        AssignmentRepository::addAssignment(idMeera, "EC205", "Digital Signal Processing", "Lecture", 1.0,
                                            "Monday", QTime(10, 0), QTime(13, 0), "EC-102", "Fall 2026");
        AssignmentRepository::addAssignment(idMeera, "EC205L", "DSP Hardware Lab", "Lab / Practical", 0.75,
                                            "Thursday", QTime(9, 0), QTime(13, 0), "DSP-Lab", "Fall 2026");
    }

    if (idVikram != -1) {
        AssignmentRepository::addAssignment(idVikram, "MA102", "Linear Algebra & Matrices", "Lecture", 1.0,
                                            "Tuesday", QTime(10, 0), QTime(13, 0), "Main-Hall-A", "Fall 2026");
        AssignmentRepository::addAssignment(idVikram, "MA204", "Numerical Optimization", "Lecture", 1.0,
                                            "Thursday", QTime(10, 0), QTime(13, 0), "Main-Hall-A", "Fall 2026");
    }

    if (idKavita != -1) {
        AssignmentRepository::addAssignment(idKavita, "ME301", "Thermodynamics II", "Lecture", 1.0,
                                            "Wednesday", QTime(9, 0), QTime(12, 0), "ME-201", "Fall 2026");
    }

    if (idAnanya != -1) {
        RequestRepository::submitAdjustmentRequest(idAnanya, "Conference / Academic Leave", 2.0,
                                                   "Presenting keynote paper at IEEE ICML Symposium (Nov 2026).");
    }

    AuditRepository::logAudit("SYSTEM", "System", "INIT", "Initialized database with RBAC roles and sample schedules.");
}
