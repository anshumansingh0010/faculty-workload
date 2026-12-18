#ifndef SCHEDULERSERVICE_H
#define SCHEDULERSERVICE_H

#include <QList>
#include <QString>
#include <QStringList>
#include <QTime>

struct FacultyRecommendation {
    int facultyId = -1;
    QString name;
    QString department;
    double remainingCapacity = 0.0;
    bool isConflictFree = true;
};

struct SlotRecommendation {
    QString dayOfWeek;
    QTime startTime;
    QTime endTime;
    QString roomName;
    int roomCapacity = 0;
    QString roomType;
};

class SchedulerService {
public:
    static bool checkScheduleConflict(int facultyId, const QString &room,
                                      const QString &semester, const QString &dayOfWeek,
                                      const QTime &startTime, const QTime &endTime,
                                      QString &conflictDetails,
                                      int excludeAssignmentId = -1);

    static bool validateRoomSuitability(const QString &courseCode, const QString &roomName,
                                        QString &warningMsg);

    static bool addRecurringAssignments(int facultyId, const QString &courseCode,
                                        const QString &courseName, const QString &activityType,
                                        double weightFactor, const QStringList &daysOfWeek,
                                        const QTime &startTime, const QTime &endTime,
                                        const QString &room, const QString &semester,
                                        QString &errorMsg);

    static QList<FacultyRecommendation> recommendFaculty(const QString &department,
                                                         const QString &semester,
                                                         const QString &dayOfWeek = QString(),
                                                         const QTime &startTime = QTime(),
                                                         const QTime &endTime = QTime());

    static QList<SlotRecommendation> recommendSlots(int facultyId,
                                                   const QString &semester,
                                                   double durationHours,
                                                   const QString &requiredRoomType = QString(),
                                                   int minCapacity = 0,
                                                   int maxResults = 15);
};

#endif // SCHEDULERSERVICE_H
