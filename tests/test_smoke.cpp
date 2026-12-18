#include <QtTest>
#include "db/DatabaseManager.h"
#include "db/FacultyRepository.h"
#include "db/UserRepository.h"
#include "services/SchedulerService.h"
#include "services/WorkloadService.h"

class SmokeTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY(DatabaseManager::initInMemory());
    }

    void cleanupTestCase() {
        DatabaseManager::close();
    }

    void testSeededUsersAndAuth() {
        UserAccount admin;
        QVERIFY(UserRepository::authenticateUser("admin", "admin123", admin));
        QCOMPARE(admin.role, QString("Admin"));

        UserAccount bad;
        QVERIFY(!UserRepository::authenticateUser("admin", "wrongpass", bad));
    }

    void testConflictDetection() {
        const auto faculty = FacultyRepository::getFacultyList("Computer Science");
        QVERIFY(!faculty.isEmpty());
        int ananyaId = -1;
        for (const auto &f : faculty) {
            if (f.name.contains("Ananya")) ananyaId = f.id;
        }
        QVERIFY(ananyaId > 0);

        QString conflict;
        // Ananya teaches CS401 on Monday 09:00-11:00 in LH-101 (Fall 2026)
        QVERIFY(SchedulerService::checkScheduleConflict(
            ananyaId, "LH-999", "Fall 2026", "Monday", QTime(10, 0), QTime(12, 0), conflict));
        QVERIFY(conflict.contains("Faculty Clash"));

        // Different faculty, same room LH-101 on Monday 09:00-11:00 -> Room clash
        QVERIFY(SchedulerService::checkScheduleConflict(
            9999, "LH-101", "Fall 2026", "Monday", QTime(10, 0), QTime(12, 0), conflict));
        QVERIFY(conflict.contains("Room Clash"));
    }

    void testWorkloadSummaries() {
        const auto summaries = WorkloadService::getWorkloadSummaries("Fall 2026");
        QCOMPARE(summaries.size(), 5);
    }
};

QTEST_MAIN(SmokeTests)
#include "test_smoke.moc"
