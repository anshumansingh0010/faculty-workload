#include "WorkloadService.h"
#include <QMap>
#include <QSqlQuery>
#include <algorithm>

QList<WorkloadSummary> WorkloadService::getWorkloadSummaries(const QString &semesterFilter,
                                                             const QString &deptFilter,
                                                             const QString &searchQuery,
                                                             int specificFacultyId) {
    QList<WorkloadSummary> list;

    // Pre-aggregate approved capacity-reducing adjustments per faculty
    QMap<int, double> reductionsByFaculty;
    {
        QString reqSql = R"(
            SELECT faculty_id, COALESCE(SUM(requested_hours), 0)
            FROM adjustment_requests
            WHERE status = 'Approved' AND impact_mode = 'ReduceCapacity'
        )";
        if (semesterFilter != "All Semesters") {
            reqSql += " AND (semester = :sem OR semester = 'All Semesters')";
        }
        reqSql += " GROUP BY faculty_id";

        QSqlQuery reqQuery;
        reqQuery.prepare(reqSql);
        if (semesterFilter != "All Semesters") reqQuery.bindValue(":sem", semesterFilter);
        if (reqQuery.exec()) {
            while (reqQuery.next()) {
                reductionsByFaculty[reqQuery.value(0).toInt()] = reqQuery.value(1).toDouble();
            }
        }
    }

    QString joinCond = "f.id = a.faculty_id";
    if (semesterFilter != "All Semesters") {
        joinCond += " AND a.semester = :sem";
    }

    QString sql = QString(R"(
        SELECT f.id, f.name, f.department, f.designation, f.max_hours,
               COALESCE(SUM(a.raw_hours), 0),
               COALESCE(SUM(a.effective_hours), 0),
               COUNT(a.id)
        FROM faculty f
        LEFT JOIN assignments a ON %1
        WHERE 1=1
    )").arg(joinCond);

    if (deptFilter != "All Departments") sql += " AND f.department = :dept";
    if (specificFacultyId > 0) sql += " AND f.id = :fid";
    if (!searchQuery.trimmed().isEmpty()) {
        sql += " AND (f.name LIKE :search OR f.department LIKE :search OR f.designation LIKE :search)";
    }

    sql += " GROUP BY f.id ORDER BY f.name ASC";

    QSqlQuery query;
    query.prepare(sql);
    if (semesterFilter != "All Semesters") query.bindValue(":sem", semesterFilter);
    if (deptFilter != "All Departments") query.bindValue(":dept", deptFilter);
    if (specificFacultyId > 0) query.bindValue(":fid", specificFacultyId);
    if (!searchQuery.trimmed().isEmpty()) query.bindValue(":search", "%" + searchQuery.trimmed() + "%");

    if (query.exec()) {
        while (query.next()) {
            WorkloadSummary ws;
            ws.facultyId = query.value(0).toInt();
            ws.name = query.value(1).toString();
            ws.department = query.value(2).toString();
            ws.designation = query.value(3).toString();
            ws.maxHours = query.value(4).toDouble();
            ws.approvedReductionHours = reductionsByFaculty.value(ws.facultyId, 0.0);
            ws.effectiveCapacity = std::max(0.0, ws.maxHours - ws.approvedReductionHours);
            ws.rawHours = query.value(5).toDouble();
            ws.effectiveHours = query.value(6).toDouble();
            ws.courseCount = query.value(7).toInt();
            list.append(ws);
        }
    }
    return list;
}

QList<DepartmentStat> WorkloadService::getDepartmentStats(const QString &semesterFilter,
                                                          const QString &deptFilter) {
    QList<DepartmentStat> stats;
    const auto summaries = getWorkloadSummaries(semesterFilter, deptFilter, "", -1);

    QMap<QString, DepartmentStat> map;
    for (const auto &ws : summaries) {
        auto &st = map[ws.department];
        st.department = ws.department;
        st.facultyCount += 1;
        st.totalEffectiveHours += ws.effectiveHours;
        st.totalMaxCapacity += ws.effectiveCapacity;
    }

    for (auto it = map.begin(); it != map.end(); ++it) {
        DepartmentStat st = it.value();
        st.avgUtilization = (st.totalMaxCapacity > 0)
                                ? (st.totalEffectiveHours / st.totalMaxCapacity) * 100.0
                                : 0.0;
        stats.append(st);
    }
    return stats;
}
