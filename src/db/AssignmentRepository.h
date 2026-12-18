#ifndef ASSIGNMENTREPOSITORY_H
#define ASSIGNMENTREPOSITORY_H

#include "models/Models.h"
#include <QList>
#include <QString>
#include <QTime>

class AssignmentRepository {
public:
    static bool addAssignment(int facultyId, const QString &courseCode,
                              const QString &courseName, const QString &activityType,
                              double weightFactor, const QString &dayOfWeek,
                              const QTime &startTime, const QTime &endTime,
                              const QString &room, const QString &semester);

    static bool updateAssignment(int assignmentId, int facultyId, const QString &courseCode,
                                 const QString &courseName, const QString &activityType,
                                 double weightFactor, const QString &dayOfWeek,
                                 const QTime &startTime, const QTime &endTime,
                                 const QString &room, const QString &semester);

    static bool deleteAssignment(int assignmentId);

    static Assignment getAssignmentById(int assignmentId);

    static QList<Assignment> getAssignments(const QString &semesterFilter = "All Semesters",
                                            const QString &deptFilter = "All Departments",
                                            const QString &searchQuery = "",
                                            int specificFacultyId = -1);

    static QList<Assignment> getFacultySchedule(int facultyId, const QString &semester);
    static QList<Assignment> getRoomSchedule(const QString &room, const QString &semester);
};

#endif // ASSIGNMENTREPOSITORY_H
