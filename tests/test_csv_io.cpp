#include <QtTest>
#include <QTemporaryDir>
#include "db/CatalogRepository.h"
#include "db/DatabaseManager.h"
#include "db/FacultyRepository.h"
#include "services/ExportImportService.h"

class CsvIoTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY(DatabaseManager::initInMemory());
    }

    void cleanupTestCase() {
        DatabaseManager::close();
    }

    void testRfc4180EscapingAndParsing() {
        const QString raw = "Hello, \"World\"\nLine2";
        const QString escaped = ExportImportService::escapeCsvField(raw);
        QCOMPARE(escaped, QString("\"Hello, \"\"World\"\"\nLine2\""));

        const QStringList parsed = ExportImportService::parseCsvLine("\"Dr. A, PhD\",\"Computer Science\",16.0");
        QCOMPARE(parsed.size(), 3);
        QCOMPARE(parsed[0], QString("Dr. A, PhD"));
        QCOMPARE(parsed[1], QString("Computer Science"));
        QCOMPARE(parsed[2], QString("16.0"));
    }

    void testFacultyCsvPreviewAndCommit() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString csvPath = dir.filePath("faculty.csv");

        QFile f(csvPath);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&f);
        out << "Name,Department,Designation,MaxHours\n";
        out << "\"Dr. Bulk One\",Computer Science,Professor,14.0\n";
        out << ",Computer Science,Professor,14.0\n"; // Invalid: empty name
        out << "\"Dr. Bulk Two\",Electronics,Lecturer,60.0\n"; // Invalid: maxHours > 40
        f.close();

        QString err;
        const auto rows = ExportImportService::previewFacultyCsv(csvPath, err);
        QCOMPARE(rows.size(), 3);
        QVERIFY(rows[0].valid);
        QVERIFY(!rows[1].valid);
        QVERIFY(!rows[2].valid);

        const int before = FacultyRepository::getFacultyList().size();
        const int inserted = ExportImportService::commitFacultyImport(rows, err);
        QCOMPARE(inserted, 1);
        QCOMPARE(FacultyRepository::getFacultyList().size(), before + 1);
    }

    void testRoomCsvPreviewAndCommit() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString csvPath = dir.filePath("rooms.csv");

        QFile f(csvPath);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&f);
        out << "Name,Building,Capacity,RoomType,Equipment\n";
        out << "NEW-LAB-9,Innovation Block,45,Computer Lab,\"45 PCs, Projector\"\n";
        f.close();

        QString err;
        const auto rows = ExportImportService::previewRoomsCsv(csvPath, err);
        QCOMPARE(rows.size(), 1);
        QVERIFY(rows[0].valid);
        QCOMPARE(ExportImportService::commitRoomsImport(rows, err), 1);
        QCOMPARE(CatalogRepository::getRoomByName("NEW-LAB-9").capacity, 45);
    }
};

QTEST_MAIN(CsvIoTests)
#include "test_csv_io.moc"
