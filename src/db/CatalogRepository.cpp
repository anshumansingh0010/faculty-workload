#include "CatalogRepository.h"
#include <QSqlError>
#include <QSqlQuery>

QList<DepartmentInfo> CatalogRepository::getDepartments() {
    QList<DepartmentInfo> list;
    QSqlQuery q("SELECT id, name, code FROM departments ORDER BY name ASC");
    while (q.next()) {
        list.append({q.value(0).toInt(), q.value(1).toString(), q.value(2).toString()});
    }
    return list;
}

bool CatalogRepository::addDepartment(const QString &name, const QString &code, QString &errorMsg) {
    if (name.trimmed().isEmpty()) {
        errorMsg = "Department name is required.";
        return false;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO departments (name, code) VALUES (:n, :c)");
    q.bindValue(":n", name.trimmed());
    q.bindValue(":c", code.trimmed().toUpper());
    if (!q.exec()) {
        errorMsg = "Department already exists or invalid.";
        return false;
    }
    return true;
}

bool CatalogRepository::deleteDepartment(int id) {
    QSqlQuery q;
    q.prepare("DELETE FROM departments WHERE id = :id");
    q.bindValue(":id", id);
    return q.exec();
}

QList<SemesterInfo> CatalogRepository::getSemesters(bool activeOnly) {
    QList<SemesterInfo> list;
    QString sql = "SELECT id, name, start_date, end_date, is_active FROM semesters";
    if (activeOnly) sql += " WHERE is_active = 1";
    sql += " ORDER BY id ASC";
    QSqlQuery q(sql);
    while (q.next()) {
        list.append({
            q.value(0).toInt(),
            q.value(1).toString(),
            q.value(2).toString(),
            q.value(3).toString(),
            q.value(4).toInt() != 0
        });
    }
    return list;
}

bool CatalogRepository::addSemester(const QString &name, const QString &startDate, const QString &endDate,
                                    bool isActive, QString &errorMsg) {
    if (name.trimmed().isEmpty()) {
        errorMsg = "Semester name is required.";
        return false;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO semesters (name, start_date, end_date, is_active) VALUES (:n, :s, :e, :a)");
    q.bindValue(":n", name.trimmed());
    q.bindValue(":s", startDate.trimmed());
    q.bindValue(":e", endDate.trimmed());
    q.bindValue(":a", isActive ? 1 : 0);
    if (!q.exec()) {
        errorMsg = "Semester already exists.";
        return false;
    }
    return true;
}

bool CatalogRepository::setSemesterActive(int id, bool active) {
    QSqlQuery q;
    q.prepare("UPDATE semesters SET is_active = :a WHERE id = :id");
    q.bindValue(":a", active ? 1 : 0);
    q.bindValue(":id", id);
    return q.exec();
}

bool CatalogRepository::deleteSemester(int id) {
    QSqlQuery q;
    q.prepare("DELETE FROM semesters WHERE id = :id");
    q.bindValue(":id", id);
    return q.exec();
}

QList<ActivityTypeInfo> CatalogRepository::getActivityTypes() {
    QList<ActivityTypeInfo> list;
    QSqlQuery q("SELECT id, name, weight_factor, color_hex FROM activity_types ORDER BY id ASC");
    while (q.next()) {
        list.append({q.value(0).toInt(), q.value(1).toString(), q.value(2).toDouble(), q.value(3).toString()});
    }
    return list;
}

bool CatalogRepository::addActivityType(const QString &name, double weightFactor, const QString &colorHex, QString &errorMsg) {
    if (name.trimmed().isEmpty()) {
        errorMsg = "Activity type name is required.";
        return false;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO activity_types (name, weight_factor, color_hex) VALUES (:n, :w, :c)");
    q.bindValue(":n", name.trimmed());
    q.bindValue(":w", weightFactor);
    q.bindValue(":c", colorHex.trimmed().isEmpty() ? "#DBEAFE" : colorHex.trimmed());
    if (!q.exec()) {
        errorMsg = "Activity type already exists.";
        return false;
    }
    return true;
}

bool CatalogRepository::deleteActivityType(int id) {
    QSqlQuery q;
    q.prepare("DELETE FROM activity_types WHERE id = :id");
    q.bindValue(":id", id);
    return q.exec();
}

QList<RoomInfo> CatalogRepository::getRooms() {
    QList<RoomInfo> list;
    QSqlQuery q("SELECT id, name, building, capacity, room_type, equipment FROM rooms ORDER BY name ASC");
    while (q.next()) {
        list.append({
            q.value(0).toInt(),
            q.value(1).toString(),
            q.value(2).toString(),
            q.value(3).toInt(),
            q.value(4).toString(),
            q.value(5).toString()
        });
    }
    return list;
}

RoomInfo CatalogRepository::getRoomByName(const QString &name) {
    QSqlQuery q;
    q.prepare("SELECT id, name, building, capacity, room_type, equipment FROM rooms WHERE LOWER(name) = LOWER(:n)");
    q.bindValue(":n", name.trimmed());
    if (q.exec() && q.next()) {
        return {
            q.value(0).toInt(),
            q.value(1).toString(),
            q.value(2).toString(),
            q.value(3).toInt(),
            q.value(4).toString(),
            q.value(5).toString()
        };
    }
    return {};
}

bool CatalogRepository::addRoom(const QString &name, const QString &building, int capacity,
                                const QString &roomType, const QString &equipment, QString &errorMsg) {
    if (name.trimmed().isEmpty()) {
        errorMsg = "Room name is required.";
        return false;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO rooms (name, building, capacity, room_type, equipment) VALUES (:n, :b, :c, :t, :eq)");
    q.bindValue(":n", name.trimmed());
    q.bindValue(":b", building.trimmed());
    q.bindValue(":c", capacity);
    q.bindValue(":t", roomType.trimmed());
    q.bindValue(":eq", equipment.trimmed());
    if (!q.exec()) {
        errorMsg = "Room already exists.";
        return false;
    }
    return true;
}

bool CatalogRepository::deleteRoom(int id) {
    QSqlQuery q;
    q.prepare("DELETE FROM rooms WHERE id = :id");
    q.bindValue(":id", id);
    return q.exec();
}

QList<CourseInfo> CatalogRepository::getCourses(const QString &deptFilter) {
    QList<CourseInfo> list;
    QString sql = "SELECT id, code, name, department, default_activity_type, default_hours, expected_enrollment, required_room_type FROM courses";
    if (deptFilter != "All Departments") {
        sql += " WHERE department = :dept";
    }
    sql += " ORDER BY code ASC";

    QSqlQuery q;
    q.prepare(sql);
    if (deptFilter != "All Departments") q.bindValue(":dept", deptFilter);
    if (q.exec()) {
        while (q.next()) {
            list.append({
                q.value(0).toInt(),
                q.value(1).toString(),
                q.value(2).toString(),
                q.value(3).toString(),
                q.value(4).toString(),
                q.value(5).toDouble(),
                q.value(6).toInt(),
                q.value(7).toString()
            });
        }
    }
    return list;
}

CourseInfo CatalogRepository::getCourseByCode(const QString &code) {
    QSqlQuery q;
    q.prepare("SELECT id, code, name, department, default_activity_type, default_hours, expected_enrollment, required_room_type "
              "FROM courses WHERE LOWER(code) = LOWER(:c)");
    q.bindValue(":c", code.trimmed());
    if (q.exec() && q.next()) {
        return {
            q.value(0).toInt(),
            q.value(1).toString(),
            q.value(2).toString(),
            q.value(3).toString(),
            q.value(4).toString(),
            q.value(5).toDouble(),
            q.value(6).toInt(),
            q.value(7).toString()
        };
    }
    return {};
}

bool CatalogRepository::addCourse(const QString &code, const QString &name, const QString &department,
                                  const QString &defaultActivityType, double defaultHours,
                                  int expectedEnrollment, const QString &requiredRoomType, QString &errorMsg) {
    if (code.trimmed().isEmpty() || name.trimmed().isEmpty()) {
        errorMsg = "Course code and name are required.";
        return false;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO courses (code, name, department, default_activity_type, default_hours, expected_enrollment, required_room_type) "
              "VALUES (:c, :n, :d, :a, :h, :e, :rt)");
    q.bindValue(":c", code.trimmed().toUpper());
    q.bindValue(":n", name.trimmed());
    q.bindValue(":d", department.trimmed());
    q.bindValue(":a", defaultActivityType.trimmed());
    q.bindValue(":h", defaultHours);
    q.bindValue(":e", expectedEnrollment);
    q.bindValue(":rt", requiredRoomType.trimmed());
    if (!q.exec()) {
        errorMsg = "Course code already exists.";
        return false;
    }
    return true;
}

bool CatalogRepository::deleteCourse(int id) {
    QSqlQuery q;
    q.prepare("DELETE FROM courses WHERE id = :id");
    q.bindValue(":id", id);
    return q.exec();
}
