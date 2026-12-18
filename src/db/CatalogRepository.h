#ifndef CATALOGREPOSITORY_H
#define CATALOGREPOSITORY_H

#include "models/Models.h"
#include <QList>
#include <QString>

class CatalogRepository {
public:
    // Departments
    static QList<DepartmentInfo> getDepartments();
    static bool addDepartment(const QString &name, const QString &code, QString &errorMsg);
    static bool deleteDepartment(int id);

    // Semesters
    static QList<SemesterInfo> getSemesters(bool activeOnly = false);
    static bool addSemester(const QString &name, const QString &startDate, const QString &endDate,
                            bool isActive, QString &errorMsg);
    static bool setSemesterActive(int id, bool active);
    static bool deleteSemester(int id);

    // Activity Types
    static QList<ActivityTypeInfo> getActivityTypes();
    static bool addActivityType(const QString &name, double weightFactor, const QString &colorHex, QString &errorMsg);
    static bool deleteActivityType(int id);

    // Rooms
    static QList<RoomInfo> getRooms();
    static RoomInfo getRoomByName(const QString &name);
    static bool addRoom(const QString &name, const QString &building, int capacity,
                        const QString &roomType, const QString &equipment, QString &errorMsg);
    static bool deleteRoom(int id);

    // Courses
    static QList<CourseInfo> getCourses(const QString &deptFilter = "All Departments");
    static CourseInfo getCourseByCode(const QString &code);
    static bool addCourse(const QString &code, const QString &name, const QString &department,
                          const QString &defaultActivityType, double defaultHours,
                          int expectedEnrollment, const QString &requiredRoomType, QString &errorMsg);
    static bool deleteCourse(int id);
};

#endif // CATALOGREPOSITORY_H
