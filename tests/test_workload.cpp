#include <QtTest>
#include "db/DatabaseManager.h"
#include "db/CatalogRepository.h"
#include "db/FacultyRepository.h"
#include "db/RequestRepository.h"
#include "services/WorkloadService.h"

class WorkloadTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY(DatabaseManager::initInMemory());
    }

    void cleanupTestCase() {
        DatabaseManager::close();
    }

    void testCatalogsSeeded() {
        QVERIFY(CatalogRepository::getDepartments().size() >= 5);
        QVERIFY(CatalogRepository::getSemesters().size() >= 3);
        QVERIFY(CatalogRepository::getActivityTypes().size() >= 3);
        QVERIFY(CatalogRepository::getRooms().size() >= 5);
        QVERIFY(CatalogRepository::getCourses().size() >= 5);
    }

    void testApprovedAdjustmentReducesEffectiveCapacity() {
        const auto faculty = FacultyRepository::getFacultyList("Computer Science");
        int ananyaId = -1;
        for (const auto &f : faculty) {
            if (f.name.contains("Ananya")) ananyaId = f.id;
        }
        QVERIFY(ananyaId > 0);

        // Before approval: maxHours = 14.0, effectiveCapacity = 14.0
        auto before = WorkloadService::getWorkloadSummaries("Fall 2026", "Computer Science", "", ananyaId);
        QCOMPARE(before.size(), 1);
        QCOMPARE(before[0].effectiveCapacity, 14.0);

        // Approve the seeded pending request (2.0 hrs)
        const auto reqs = RequestRepository::getAdjustmentRequests("Computer Science", ananyaId);
        QVERIFY(!reqs.isEmpty());
        const int reqId = reqs.first().id;

        UserAccount hod;
        hod.username = "hod_cs";
        hod.role = "HOD";
        hod.department = "Computer Science";

        QString err;
        QVERIFY(RequestRepository::updateRequestStatus(reqId, "Approved", hod, err));

        // Re-approving an already-approved request must fail
        QVERIFY(!RequestRepository::updateRequestStatus(reqId, "Rejected", hod, err));

        // After approval: effectiveCapacity = 14.0 - 2.0 = 12.0
        auto after = WorkloadService::getWorkloadSummaries("Fall 2026", "Computer Science", "", ananyaId);
        QCOMPARE(after.size(), 1);
        QCOMPARE(after[0].approvedReductionHours, 2.0);
        QCOMPARE(after[0].effectiveCapacity, 12.0);
    }
};

QTEST_MAIN(WorkloadTests)
#include "test_workload.moc"
