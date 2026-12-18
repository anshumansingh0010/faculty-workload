#include <QtTest>
#include "db/AssignmentRepository.h"
#include "db/DatabaseManager.h"
#include "db/FacultyRepository.h"
#include "services/SchedulerService.h"

class SchedulerTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY(DatabaseManager::initInMemory());
    }

    void cleanupTestCase() {
        DatabaseManager::close();
    }

    void testEditExcludingSelfAndRecurringAtomicRollback() {
        const auto list = AssignmentRepository::getAssignments("Fall 2026");
        QVERIFY(!list.isEmpty());
        const Assignment &first = list.first();

        // Editing the same slot (same faculty, day, time, room) excluding self must NOT clash
        QString conflict;
        QVERIFY(!SchedulerService::checkScheduleConflict(
            first.facultyId, first.room, first.semester, first.dayOfWeek,
            first.startTime, first.endTime, conflict, first.id));

        // Recurring assignment where Wednesday conflicts must rollback Monday too
        QString err;
        // Dr. Ananya has CS401 on Monday 09:00-11:00. Try Tuesday + Monday -> must fail and not insert Tuesday
        const int beforeCount = AssignmentRepository::getAssignments("Fall 2026").size();
        QVERIFY(!SchedulerService::addRecurringAssignments(
            first.facultyId, "CS999", "Test Course", "Lecture", 1.0,
            {"Tuesday", first.dayOfWeek}, first.startTime, first.endTime,
            "LH-999", first.semester, err));
        const int afterCount = AssignmentRepository::getAssignments("Fall 2026").size();
        QCOMPARE(afterCount, beforeCount);
    }

    void testRoomSuitabilityAndAutoScheduler() {
        QString warn;
        // CS401 has expected_enrollment=60, AI-Lab-2 has capacity=35 & Computer Lab -> should warn
        QVERIFY(!SchedulerService::validateRoomSuitability("CS401", "AI-Lab-2", warn));
        QVERIFY(warn.contains("capacity"));

        // CS401 in LH-101 (capacity 80, Lecture Hall) -> suitable
        QVERIFY(SchedulerService::validateRoomSuitability("CS401", "LH-101", warn));

        const auto faculty = FacultyRepository::getFacultyList("Computer Science");
        QVERIFY(!faculty.isEmpty());
        const auto recs = SchedulerService::recommendSlots(faculty.first().id, "Fall 2026", 2.0, "Lecture Hall", 60, 5);
        QVERIFY(!recs.isEmpty());
        for (const auto &s : recs) {
            QString conflict;
            QVERIFY(!SchedulerService::checkScheduleConflict(
                faculty.first().id, s.roomName, "Fall 2026", s.dayOfWeek, s.startTime, s.endTime, conflict));
        }
    }
};

QTEST_MAIN(SchedulerTests)
#include "test_scheduler.moc"
