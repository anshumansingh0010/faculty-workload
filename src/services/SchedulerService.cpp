#include "SchedulerService.h"
#include "WorkloadService.h"
#include "db/AssignmentRepository.h"
#include "db/CatalogRepository.h"
#include "db/DatabaseManager.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <algorithm>

bool SchedulerService::checkScheduleConflict(int facultyId, const QString &room,
                                             const QString &semester, const QString &dayOfWeek,
                                             const QTime &startTime, const QTime &endTime,
                                             QString &conflictDetails,
                                             int excludeAssignmentId) {
    QSqlQuery query;
    QString sql = R"(
        SELECT a.id, a.faculty_id, f.name, a.course_code, a.course_name, a.start_time, a.end_time, a.room
        FROM assignments a
        JOIN faculty f ON a.faculty_id = f.id
        WHERE a.semester = :sem AND a.day_of_week = :day
    )";
    if (excludeAssignmentId > 0) {
        sql += " AND a.id != :excludeId";
    }

    query.prepare(sql);
    query.bindValue(":sem", semester);
    query.bindValue(":day", dayOfWeek);
    if (excludeAssignmentId > 0) {
        query.bindValue(":excludeId", excludeAssignmentId);
    }

    if (!query.exec()) return false;

    const QString cleanRoom = room.trimmed();

    while (query.next()) {
        const int existFid = query.value(1).toInt();
        const QString existFacName = query.value(2).toString();
        const QString existCode = query.value(3).toString();
        const QString existTitle = query.value(4).toString();
        const QTime existStart = QTime::fromString(query.value(5).toString(), "HH:mm");
        const QTime existEnd = QTime::fromString(query.value(6).toString(), "HH:mm");
        const QString existRoom = query.value(7).toString().trimmed();

        const bool timeOverlaps = (startTime < existEnd && existStart < endTime);
        if (!timeOverlaps) continue;

        if (existFid == facultyId) {
            conflictDetails = QString("[Faculty Clash] %1 is already teaching %2 (%3) from %4 to %5 in %6.")
                                  .arg(existFacName, existCode, existTitle,
                                       existStart.toString("HH:mm"), existEnd.toString("HH:mm"), existRoom);
            return true;
        }

        if (!cleanRoom.isEmpty() && cleanRoom.compare("TBD", Qt::CaseInsensitive) != 0 &&
            existRoom.compare(cleanRoom, Qt::CaseInsensitive) == 0) {
            conflictDetails = QString("[Room Clash] Room '%1' is already booked by %2 for %3 (%4) from %5 to %6.")
                                  .arg(existRoom, existFacName, existCode, existTitle,
                                       existStart.toString("HH:mm"), existEnd.toString("HH:mm"));
            return true;
        }
    }
    return false;
}

bool SchedulerService::validateRoomSuitability(const QString &courseCode, const QString &roomName,
                                               QString &warningMsg) {
    const CourseInfo course = CatalogRepository::getCourseByCode(courseCode);
    const RoomInfo room = CatalogRepository::getRoomByName(roomName);
    if (course.id <= 0 || room.id <= 0) {
        return true; // Not in catalog; skip suitability warning
    }

    QStringList warnings;
    if (course.expectedEnrollment > room.capacity) {
        warnings << QString("Expected enrollment (%1) exceeds room '%2' capacity (%3).")
                        .arg(course.expectedEnrollment).arg(room.name).arg(room.capacity);
    }
    if (!course.requiredRoomType.isEmpty() &&
        room.roomType.compare(course.requiredRoomType, Qt::CaseInsensitive) != 0) {
        warnings << QString("Course '%1' requires '%2', but '%3' is '%4'.")
                        .arg(course.code, course.requiredRoomType, room.name, room.roomType);
    }

    if (!warnings.isEmpty()) {
        warningMsg = warnings.join("\n");
        return false;
    }
    return true;
}

bool SchedulerService::addRecurringAssignments(int facultyId, const QString &courseCode,
                                               const QString &courseName, const QString &activityType,
                                               double weightFactor, const QStringList &daysOfWeek,
                                               const QTime &startTime, const QTime &endTime,
                                               const QString &room, const QString &semester,
                                               QString &errorMsg) {
    if (daysOfWeek.isEmpty()) {
        errorMsg = "Select at least one day of the week.";
        return false;
    }

    for (const QString &day : daysOfWeek) {
        QString conflict;
        if (checkScheduleConflict(facultyId, room, semester, day, startTime, endTime, conflict)) {
            errorMsg = QString("Conflict on %1 (%2-%3):\n%4")
                           .arg(day, startTime.toString("HH:mm"), endTime.toString("HH:mm"), conflict);
            return false;
        }
    }

    QSqlDatabase db = DatabaseManager::database();
    const bool startedTx = db.transaction();
    for (const QString &day : daysOfWeek) {
        if (!AssignmentRepository::addAssignment(facultyId, courseCode, courseName, activityType,
                                                 weightFactor, day, startTime, endTime, room, semester)) {
            if (startedTx) db.rollback();
            errorMsg = "Database error while inserting recurring assignment on " + day;
            return false;
        }
    }
    if (startedTx && !db.commit()) {
        db.rollback();
        errorMsg = "Failed to commit recurring assignment transaction.";
        return false;
    }
    return true;
}

QList<FacultyRecommendation> SchedulerService::recommendFaculty(const QString &department,
                                                                const QString &semester,
                                                                const QString &dayOfWeek,
                                                                const QTime &startTime,
                                                                const QTime &endTime) {
    const auto summaries = WorkloadService::getWorkloadSummaries(
        semester, department.isEmpty() ? "All Departments" : department
    );

    QList<FacultyRecommendation> recs;
    for (const auto &ws : summaries) {
        FacultyRecommendation r;
        r.facultyId = ws.facultyId;
        r.name = ws.name;
        r.department = ws.department;
        r.remainingCapacity = ws.effectiveCapacity - ws.effectiveHours;
        if (!dayOfWeek.isEmpty() && startTime.isValid() && endTime.isValid() && startTime < endTime) {
            QString dummy;
            r.isConflictFree = !checkScheduleConflict(ws.facultyId, "", semester, dayOfWeek, startTime, endTime, dummy);
        }
        recs.append(r);
    }

    std::sort(recs.begin(), recs.end(), [](const FacultyRecommendation &a, const FacultyRecommendation &b) {
        if (a.isConflictFree != b.isConflictFree) return a.isConflictFree > b.isConflictFree;
        return a.remainingCapacity > b.remainingCapacity;
    });
    return recs;
}

QList<SlotRecommendation> SchedulerService::recommendSlots(int facultyId,
                                                          const QString &semester,
                                                          double durationHours,
                                                          const QString &requiredRoomType,
                                                          int minCapacity,
                                                          int maxResults) {
    QList<SlotRecommendation> results;
    if (durationHours <= 0.0) return results;

    const int durationSecs = static_cast<int>(durationHours * 3600.0);
    const QStringList days = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    const auto allRooms = CatalogRepository::getRooms();

    QList<RoomInfo> candidateRooms;
    for (const auto &r : allRooms) {
        if (r.capacity < minCapacity) continue;
        if (!requiredRoomType.isEmpty() && r.roomType.compare(requiredRoomType, Qt::CaseInsensitive) != 0) continue;
        candidateRooms.append(r);
    }
    if (candidateRooms.isEmpty()) candidateRooms = allRooms;

    for (const QString &day : days) {
        for (int mins = 8 * 60; mins <= 18 * 60; mins += 30) {
            const QTime start(mins / 60, mins % 60);
            const QTime end = start.addSecs(durationSecs);
            if (end > QTime(19, 0) || end <= start) continue;

            // Check faculty availability first
            QString dummy;
            if (checkScheduleConflict(facultyId, "", semester, day, start, end, dummy)) {
                continue;
            }

            for (const auto &room : candidateRooms) {
                if (!checkScheduleConflict(facultyId, room.name, semester, day, start, end, dummy)) {
                    results.append({day, start, end, room.name, room.capacity, room.roomType});
                    if (results.size() >= maxResults) return results;
                    break; // One best room per time slot to give diverse slot options
                }
            }
        }
    }
    return results;
}
