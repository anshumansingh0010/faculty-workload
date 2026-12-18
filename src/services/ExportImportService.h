#ifndef EXPORTIMPORTSERVICE_H
#define EXPORTIMPORTSERVICE_H

#include "models/Models.h"
#include <QList>
#include <QString>
#include <QStringList>

struct CsvImportPreviewRow {
    int lineNumber = 0;
    QStringList fields;
    bool valid = true;
    QString error;
};

class ExportImportService {
public:
    static QString escapeCsvField(const QString &field);
    static QStringList parseCsvLine(const QString &line);

    static bool exportWorkloadSummaryCsv(const QString &filePath, const QList<WorkloadSummary> &summaries, QString &errorMsg);
    static bool exportAssignmentsCsv(const QString &filePath, const QList<Assignment> &assignments, QString &errorMsg);
    static bool exportAuditLogsCsv(const QString &filePath, const QList<AuditEntry> &logs, QString &errorMsg);

    static QList<CsvImportPreviewRow> previewFacultyCsv(const QString &filePath, QString &errorMsg);
    static int commitFacultyImport(const QList<CsvImportPreviewRow> &rows, QString &errorMsg);

    static QList<CsvImportPreviewRow> previewCoursesCsv(const QString &filePath, QString &errorMsg);
    static int commitCoursesImport(const QList<CsvImportPreviewRow> &rows, QString &errorMsg);

    static QList<CsvImportPreviewRow> previewRoomsCsv(const QString &filePath, QString &errorMsg);
    static int commitRoomsImport(const QList<CsvImportPreviewRow> &rows, QString &errorMsg);
};

#endif // EXPORTIMPORTSERVICE_H
