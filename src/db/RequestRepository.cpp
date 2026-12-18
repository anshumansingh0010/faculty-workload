#include "RequestRepository.h"
#include <QDateTime>
#include <QSqlQuery>

bool RequestRepository::submitAdjustmentRequest(int facultyId, const QString &requestType,
                                                double requestedHours, const QString &reason,
                                                const QString &semester, const QString &impactMode) {
    QSqlQuery query;
    query.prepare(R"(
        INSERT INTO adjustment_requests (faculty_id, request_type, requested_hours, reason, status, created_at, semester, impact_mode)
        VALUES (:fid, :rtype, :hrs, :reason, 'Pending', :ts, :sem, :mode)
    )");
    query.bindValue(":fid", facultyId);
    query.bindValue(":rtype", requestType);
    query.bindValue(":hrs", requestedHours);
    query.bindValue(":reason", reason);
    query.bindValue(":ts", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"));
    query.bindValue(":sem", semester);
    query.bindValue(":mode", impactMode);
    return query.exec();
}

bool RequestRepository::updateRequestStatus(int requestId, const QString &newStatus,
                                            const UserAccount &reviewer, QString &errorMsg) {
    if (reviewer.role != "Admin" && reviewer.role != "HOD") {
        errorMsg = "Only Admin or HOD can review adjustment requests.";
        return false;
    }

    QSqlQuery check;
    check.prepare(R"(
        SELECT r.status, f.department
        FROM adjustment_requests r
        JOIN faculty f ON r.faculty_id = f.id
        WHERE r.id = :id
    )");
    check.bindValue(":id", requestId);
    if (!check.exec() || !check.next()) {
        errorMsg = "Adjustment request not found.";
        return false;
    }

    const QString currentStatus = check.value(0).toString();
    const QString facDept = check.value(1).toString();

    if (currentStatus != "Pending") {
        errorMsg = QString("Request #%1 has already been %2.").arg(requestId).arg(currentStatus.toLower());
        return false;
    }

    if (reviewer.role == "HOD" && facDept != reviewer.department) {
        errorMsg = "HOD can only review requests from their own department.";
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE adjustment_requests SET status = :st, reviewed_by = :rev WHERE id = :id");
    query.bindValue(":st", newStatus);
    query.bindValue(":rev", reviewer.username);
    query.bindValue(":id", requestId);
    if (!query.exec()) {
        errorMsg = "Database error while updating request status.";
        return false;
    }
    return true;
}

QList<AdjustmentRequest> RequestRepository::getAdjustmentRequests(const QString &deptFilter,
                                                                  int specificFacultyId,
                                                                  const QString &semesterFilter) {
    QList<AdjustmentRequest> list;
    QString sql = R"(
        SELECT r.id, r.faculty_id, f.name, f.department, r.request_type,
               r.requested_hours, r.reason, r.status, COALESCE(r.reviewed_by, '-'),
               r.created_at, COALESCE(r.semester, 'All Semesters'), COALESCE(r.impact_mode, 'ReduceCapacity')
        FROM adjustment_requests r
        JOIN faculty f ON r.faculty_id = f.id
        WHERE 1=1
    )";
    if (deptFilter != "All Departments") sql += " AND f.department = :dept";
    if (specificFacultyId > 0) sql += " AND r.faculty_id = :fid";
    if (semesterFilter != "All Semesters") sql += " AND (r.semester = :sem OR r.semester = 'All Semesters')";
    sql += " ORDER BY r.id DESC";

    QSqlQuery query;
    query.prepare(sql);
    if (deptFilter != "All Departments") query.bindValue(":dept", deptFilter);
    if (specificFacultyId > 0) query.bindValue(":fid", specificFacultyId);
    if (semesterFilter != "All Semesters") query.bindValue(":sem", semesterFilter);

    if (query.exec()) {
        while (query.next()) {
            AdjustmentRequest req;
            req.id = query.value(0).toInt();
            req.facultyId = query.value(1).toInt();
            req.facultyName = query.value(2).toString();
            req.department = query.value(3).toString();
            req.requestType = query.value(4).toString();
            req.requestedHours = query.value(5).toDouble();
            req.reason = query.value(6).toString();
            req.status = query.value(7).toString();
            req.reviewedBy = query.value(8).toString();
            req.createdAt = query.value(9).toString();
            req.semester = query.value(10).toString();
            req.impactMode = query.value(11).toString();
            list.append(req);
        }
    }
    return list;
}
