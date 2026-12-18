#include "ExportImportService.h"
#include "db/CatalogRepository.h"
#include "db/DatabaseManager.h"
#include "db/FacultyRepository.h"

#include <QFile>
#include <QSqlDatabase>
#include <QTextStream>

QString ExportImportService::escapeCsvField(const QString &field) {
    QString escaped = field;
    const bool needsQuotes = escaped.contains(',') || escaped.contains('"') ||
                             escaped.contains('\n') || escaped.contains('\r');
    escaped.replace("\"", "\"\"");
    return needsQuotes ? ("\"" + escaped + "\"") : escaped;
}

QStringList ExportImportService::parseCsvLine(const QString &line) {
    QStringList fields;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); ++i) {
        const QChar ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current += ch;
            }
        } else {
            if (ch == '"') {
                inQuotes = true;
            } else if (ch == ',') {
                fields << current.trimmed();
                current.clear();
            } else if (ch != '\r') {
                current += ch;
            }
        }
    }
    fields << current.trimmed();
    return fields;
}

bool ExportImportService::exportWorkloadSummaryCsv(const QString &filePath,
                                                   const QList<WorkloadSummary> &summaries,
                                                   QString &errorMsg) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errorMsg = "Cannot open file for writing: " + file.errorString();
        return false;
    }

    QTextStream out(&file);
    out << "Faculty Name,Department,Designation,Courses,Raw Hours,Effective Hours,Max Capacity,Approved Reduction,Effective Capacity,Utilization %,Status\n";
    for (const auto &ws : summaries) {
        const double util = (ws.effectiveCapacity > 0) ? (ws.effectiveHours / ws.effectiveCapacity) * 100.0 : 0.0;
        const QString status = (ws.effectiveHours > ws.effectiveCapacity) ? "OVERLOADED"
                             : (ws.effectiveHours >= 0.8 * ws.effectiveCapacity) ? "Optimal"
                                                                               : "Underloaded";
        out << escapeCsvField(ws.name) << ","
            << escapeCsvField(ws.department) << ","
            << escapeCsvField(ws.designation) << ","
            << ws.courseCount << ","
            << QString::number(ws.rawHours, 'f', 1) << ","
            << QString::number(ws.effectiveHours, 'f', 2) << ","
            << QString::number(ws.maxHours, 'f', 1) << ","
            << QString::number(ws.approvedReductionHours, 'f', 1) << ","
            << QString::number(ws.effectiveCapacity, 'f', 1) << ","
            << QString::number(util, 'f', 1) << ","
            << escapeCsvField(status) << "\n";
    }
    return true;
}

bool ExportImportService::exportAssignmentsCsv(const QString &filePath,
                                               const QList<Assignment> &assignments,
                                               QString &errorMsg) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errorMsg = "Cannot open file for writing: " + file.errorString();
        return false;
    }

    QTextStream out(&file);
    out << "Faculty,Department,Course Code,Course Name,Activity Type,Weight,Day,Start,End,Room,Raw Hours,Effective Hours,Semester\n";
    for (const auto &a : assignments) {
        out << escapeCsvField(a.facultyName) << ","
            << escapeCsvField(a.department) << ","
            << escapeCsvField(a.courseCode) << ","
            << escapeCsvField(a.courseName) << ","
            << escapeCsvField(a.activityType) << ","
            << QString::number(a.weightFactor, 'f', 2) << ","
            << escapeCsvField(a.dayOfWeek) << ","
            << a.startTime.toString("HH:mm") << ","
            << a.endTime.toString("HH:mm") << ","
            << escapeCsvField(a.room) << ","
            << QString::number(a.rawHours, 'f', 2) << ","
            << QString::number(a.effectiveHours, 'f', 2) << ","
            << escapeCsvField(a.semester) << "\n";
    }
    return true;
}

bool ExportImportService::exportAuditLogsCsv(const QString &filePath,
                                             const QList<AuditEntry> &logs,
                                             QString &errorMsg) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errorMsg = "Cannot open file for writing: " + file.errorString();
        return false;
    }

    QTextStream out(&file);
    out << "Timestamp,Username,Role,Action,Details\n";
    for (const auto &e : logs) {
        out << escapeCsvField(e.timestamp) << ","
            << escapeCsvField(e.username) << ","
            << escapeCsvField(e.role) << ","
            << escapeCsvField(e.action) << ","
            << escapeCsvField(e.details) << "\n";
    }
    return true;
}

namespace {
QList<QStringList> readCsvRows(const QString &filePath, QString &errorMsg) {
    QList<QStringList> rows;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        errorMsg = "Cannot open CSV file: " + file.errorString();
        return rows;
    }
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.trimmed().isEmpty()) continue;
        rows << ExportImportService::parseCsvLine(line);
    }
    return rows;
}
} // namespace

QList<CsvImportPreviewRow> ExportImportService::previewFacultyCsv(const QString &filePath, QString &errorMsg) {
    QList<CsvImportPreviewRow> preview;
    const auto rows = readCsvRows(filePath, errorMsg);
    for (int i = 0; i < rows.size(); ++i) {
        const auto &f = rows[i];
        if (i == 0 && !f.isEmpty() && f[0].contains("name", Qt::CaseInsensitive)) continue;
        CsvImportPreviewRow row{i + 1, f, true, ""};
        if (f.size() < 4) {
            row.valid = false;
            row.error = "Expected 4 columns: Name, Department, Designation, MaxHours";
        } else {
            bool ok = false;
            const double hrs = f[3].toDouble(&ok);
            if (f[0].isEmpty() || f[1].isEmpty() || !ok || hrs <= 0.0 || hrs > 40.0) {
                row.valid = false;
                row.error = "Invalid name, department, or max hours (1-40).";
            }
        }
        preview << row;
    }
    return preview;
}

int ExportImportService::commitFacultyImport(const QList<CsvImportPreviewRow> &rows, QString &errorMsg) {
    QSqlDatabase db = DatabaseManager::database();
    const bool tx = db.transaction();
    int count = 0;
    for (const auto &r : rows) {
        if (!r.valid) continue;
        if (!FacultyRepository::addFaculty(r.fields[0], r.fields[1], r.fields[2], r.fields[3].toDouble())) {
            if (tx) db.rollback();
            errorMsg = QString("Failed inserting faculty at line %1.").arg(r.lineNumber);
            return 0;
        }
        count++;
    }
    if (tx && !db.commit()) {
        db.rollback();
        errorMsg = "Transaction commit failed.";
        return 0;
    }
    return count;
}

QList<CsvImportPreviewRow> ExportImportService::previewCoursesCsv(const QString &filePath, QString &errorMsg) {
    QList<CsvImportPreviewRow> preview;
    const auto rows = readCsvRows(filePath, errorMsg);
    for (int i = 0; i < rows.size(); ++i) {
        const auto &f = rows[i];
        if (i == 0 && !f.isEmpty() && f[0].contains("code", Qt::CaseInsensitive)) continue;
        CsvImportPreviewRow row{i + 1, f, true, ""};
        if (f.size() < 7) {
            row.valid = false;
            row.error = "Expected 7 columns: Code, Name, Dept, ActivityType, Hours, Enrollment, RoomType";
        } else {
            bool okHrs = false, okEnr = false;
            const double hrs = f[4].toDouble(&okHrs);
            const int enr = f[5].toInt(&okEnr);
            if (f[0].isEmpty() || f[1].isEmpty() || !okHrs || hrs <= 0 || !okEnr || enr <= 0) {
                row.valid = false;
                row.error = "Invalid code, name, hours, or enrollment.";
            }
        }
        preview << row;
    }
    return preview;
}

int ExportImportService::commitCoursesImport(const QList<CsvImportPreviewRow> &rows, QString &errorMsg) {
    QSqlDatabase db = DatabaseManager::database();
    const bool tx = db.transaction();
    int count = 0;
    for (const auto &r : rows) {
        if (!r.valid) continue;
        QString err;
        if (!CatalogRepository::addCourse(r.fields[0], r.fields[1], r.fields[2], r.fields[3],
                                          r.fields[4].toDouble(), r.fields[5].toInt(), r.fields[6], err)) {
            if (tx) db.rollback();
            errorMsg = QString("Line %1: %2").arg(r.lineNumber).arg(err);
            return 0;
        }
        count++;
    }
    if (tx && !db.commit()) {
        db.rollback();
        errorMsg = "Transaction commit failed.";
        return 0;
    }
    return count;
}

QList<CsvImportPreviewRow> ExportImportService::previewRoomsCsv(const QString &filePath, QString &errorMsg) {
    QList<CsvImportPreviewRow> preview;
    const auto rows = readCsvRows(filePath, errorMsg);
    for (int i = 0; i < rows.size(); ++i) {
        const auto &f = rows[i];
        if (i == 0 && !f.isEmpty() && (f[0].contains("room", Qt::CaseInsensitive) || f[0].compare("name", Qt::CaseInsensitive) == 0)) continue;
        CsvImportPreviewRow row{i + 1, f, true, ""};
        if (f.size() < 5) {
            row.valid = false;
            row.error = "Expected 5 columns: RoomName, Building, Capacity, RoomType, Equipment";
        } else {
            bool ok = false;
            const int cap = f[2].toInt(&ok);
            if (f[0].isEmpty() || !ok || cap <= 0) {
                row.valid = false;
                row.error = "Invalid room name or capacity.";
            }
        }
        preview << row;
    }
    return preview;
}

int ExportImportService::commitRoomsImport(const QList<CsvImportPreviewRow> &rows, QString &errorMsg) {
    QSqlDatabase db = DatabaseManager::database();
    const bool tx = db.transaction();
    int count = 0;
    for (const auto &r : rows) {
        if (!r.valid) continue;
        QString err;
        if (!CatalogRepository::addRoom(r.fields[0], r.fields[1], r.fields[2].toInt(),
                                        r.fields[3], r.fields[4], err)) {
            if (tx) db.rollback();
            errorMsg = QString("Line %1: %2").arg(r.lineNumber).arg(err);
            return 0;
        }
        count++;
    }
    if (tx && !db.commit()) {
        db.rollback();
        errorMsg = "Transaction commit failed.";
        return 0;
    }
    return count;
}
