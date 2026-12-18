#include "AssignmentRepository.h"
#include <QSqlQuery>

namespace {
Assignment mapAssignmentRow(const QSqlQuery &query) {
    Assignment a;
    a.id = query.value(0).toInt();
    a.facultyId = query.value(1).toInt();
    a.facultyName = query.value(2).toString();
    a.department = query.value(3).toString();
    a.courseCode = query.value(4).toString();
    a.courseName = query.value(5).toString();
    a.activityType = query.value(6).toString();
    a.weightFactor = query.value(7).toDouble();
    a.dayOfWeek = query.value(8).toString();
    a.startTime = QTime::fromString(query.value(9).toString(), "HH:mm");
    a.endTime = QTime::fromString(query.value(10).toString(), "HH:mm");
    a.room = query.value(11).toString();
    a.rawHours = query.value(12).toDouble();
    a.effectiveHours = query.value(13).toDouble();
    a.semester = query.value(14).toString();
    return a;
}
} // namespace

bool AssignmentRepository::addAssignment(int facultyId, const QString &courseCode,
                                         const QString &courseName, const QString &activityType,
                                         double weightFactor, const QString &dayOfWeek,
                                         const QTime &startTime, const QTime &endTime,
                                         const QString &room, const QString &semester) {
    const double rawHours = startTime.secsTo(endTime) / 3600.0;
    const double effectiveHours = rawHours * weightFactor;

    QSqlQuery query;
    query.prepare(R"(
        INSERT INTO assignments (
            faculty_id, course_code, course_name, activity_type, weight_factor,
            day_of_week, start_time, end_time, room, raw_hours, effective_hours, semester
        ) VALUES (
            :fid, :code, :cname, :atype, :weight,
            :day, :stime, :etime, :room, :raw, :eff, :sem
        )
    )");
    query.bindValue(":fid", facultyId);
    query.bindValue(":code", courseCode);
    query.bindValue(":cname", courseName);
    query.bindValue(":atype", activityType);
    query.bindValue(":weight", weightFactor);
    query.bindValue(":day", dayOfWeek);
    query.bindValue(":stime", startTime.toString("HH:mm"));
    query.bindValue(":etime", endTime.toString("HH:mm"));
    query.bindValue(":room", room);
    query.bindValue(":raw", rawHours);
    query.bindValue(":eff", effectiveHours);
    query.bindValue(":sem", semester);
    return query.exec();
}

bool AssignmentRepository::updateAssignment(int assignmentId, int facultyId, const QString &courseCode,
                                            const QString &courseName, const QString &activityType,
                                            double weightFactor, const QString &dayOfWeek,
                                            const QTime &startTime, const QTime &endTime,
                                            const QString &room, const QString &semester) {
    const double rawHours = startTime.secsTo(endTime) / 3600.0;
    const double effectiveHours = rawHours * weightFactor;

    QSqlQuery query;
    query.prepare(R"(
        UPDATE assignments
        SET faculty_id = :fid, course_code = :code, course_name = :cname,
            activity_type = :atype, weight_factor = :weight, day_of_week = :day,
            start_time = :stime, end_time = :etime, room = :room,
            raw_hours = :raw, effective_hours = :eff, semester = :sem
        WHERE id = :id
    )");
    query.bindValue(":fid", facultyId);
    query.bindValue(":code", courseCode);
    query.bindValue(":cname", courseName);
    query.bindValue(":atype", activityType);
    query.bindValue(":weight", weightFactor);
    query.bindValue(":day", dayOfWeek);
    query.bindValue(":stime", startTime.toString("HH:mm"));
    query.bindValue(":etime", endTime.toString("HH:mm"));
    query.bindValue(":room", room);
    query.bindValue(":raw", rawHours);
    query.bindValue(":eff", effectiveHours);
    query.bindValue(":sem", semester);
    query.bindValue(":id", assignmentId);
    return query.exec();
}

bool AssignmentRepository::deleteAssignment(int assignmentId) {
    QSqlQuery query;
    query.prepare("DELETE FROM assignments WHERE id = :id");
    query.bindValue(":id", assignmentId);
    return query.exec();
}

Assignment AssignmentRepository::getAssignmentById(int assignmentId) {
    QSqlQuery query;
    query.prepare(R"(
        SELECT a.id, a.faculty_id, f.name, f.department, a.course_code, a.course_name,
               a.activity_type, a.weight_factor, a.day_of_week, a.start_time, a.end_time,
               a.room, a.raw_hours, a.effective_hours, a.semester
        FROM assignments a
        JOIN faculty f ON a.faculty_id = f.id
        WHERE a.id = :id
    )");
    query.bindValue(":id", assignmentId);
    if (query.exec() && query.next()) {
        return mapAssignmentRow(query);
    }
    return {};
}

QList<Assignment> AssignmentRepository::getAssignments(const QString &semesterFilter,
                                                       const QString &deptFilter,
                                                       const QString &searchQuery,
                                                       int specificFacultyId) {
    QList<Assignment> list;
    QString sql = R"(
        SELECT a.id, a.faculty_id, f.name, f.department, a.course_code, a.course_name,
               a.activity_type, a.weight_factor, a.day_of_week, a.start_time, a.end_time,
               a.room, a.raw_hours, a.effective_hours, a.semester
        FROM assignments a
        JOIN faculty f ON a.faculty_id = f.id
        WHERE 1=1
    )";

    if (semesterFilter != "All Semesters") sql += " AND a.semester = :sem";
    if (deptFilter != "All Departments") sql += " AND f.department = :dept";
    if (specificFacultyId > 0) sql += " AND a.faculty_id = :fid";
    if (!searchQuery.trimmed().isEmpty()) {
        sql += " AND (f.name LIKE :search OR a.course_code LIKE :search OR a.course_name LIKE :search OR a.room LIKE :search)";
    }

    sql += R"(
        ORDER BY f.name ASC,
        CASE a.day_of_week
            WHEN 'Monday' THEN 1 WHEN 'Tuesday' THEN 2 WHEN 'Wednesday' THEN 3
            WHEN 'Thursday' THEN 4 WHEN 'Friday' THEN 5 WHEN 'Saturday' THEN 6 ELSE 7
        END,
        a.start_time ASC
    )";

    QSqlQuery query;
    query.prepare(sql);
    if (semesterFilter != "All Semesters") query.bindValue(":sem", semesterFilter);
    if (deptFilter != "All Departments") query.bindValue(":dept", deptFilter);
    if (specificFacultyId > 0) query.bindValue(":fid", specificFacultyId);
    if (!searchQuery.trimmed().isEmpty()) query.bindValue(":search", "%" + searchQuery.trimmed() + "%");

    if (query.exec()) {
        while (query.next()) {
            list.append(mapAssignmentRow(query));
        }
    }
    return list;
}

QList<Assignment> AssignmentRepository::getFacultySchedule(int facultyId, const QString &semester) {
    return getAssignments(semester, "All Departments", "", facultyId);
}

QList<Assignment> AssignmentRepository::getRoomSchedule(const QString &room, const QString &semester) {
    QList<Assignment> list;
    QString sql = R"(
        SELECT a.id, a.faculty_id, f.name, f.department, a.course_code, a.course_name,
               a.activity_type, a.weight_factor, a.day_of_week, a.start_time, a.end_time,
               a.room, a.raw_hours, a.effective_hours, a.semester
        FROM assignments a
        JOIN faculty f ON a.faculty_id = f.id
        WHERE LOWER(a.room) = LOWER(:room)
    )";
    if (semester != "All Semesters") sql += " AND a.semester = :sem";
    sql += " ORDER BY a.start_time ASC";

    QSqlQuery query;
    query.prepare(sql);
    query.bindValue(":room", room.trimmed());
    if (semester != "All Semesters") query.bindValue(":sem", semester);
    if (query.exec()) {
        while (query.next()) {
            list.append(mapAssignmentRow(query));
        }
    }
    return list;
}
