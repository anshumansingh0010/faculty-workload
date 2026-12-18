#include "FacultyRepository.h"
#include <QSqlQuery>

bool FacultyRepository::addFaculty(const QString &name, const QString &department,
                                   const QString &designation, double maxHours) {
    QSqlQuery query;
    query.prepare("INSERT INTO faculty (name, department, designation, max_hours) "
                  "VALUES (:name, :dept, :desig, :max_hours)");
    query.bindValue(":name", name);
    query.bindValue(":dept", department);
    query.bindValue(":desig", designation);
    query.bindValue(":max_hours", maxHours);
    return query.exec();
}

bool FacultyRepository::updateFaculty(int facultyId, const QString &name,
                                      const QString &department, const QString &designation,
                                      double maxHours) {
    QSqlQuery query;
    query.prepare("UPDATE faculty SET name = :name, department = :dept, "
                  "designation = :desig, max_hours = :max_hours WHERE id = :id");
    query.bindValue(":name", name);
    query.bindValue(":dept", department);
    query.bindValue(":desig", designation);
    query.bindValue(":max_hours", maxHours);
    query.bindValue(":id", facultyId);
    return query.exec();
}

bool FacultyRepository::deleteFaculty(int facultyId) {
    QSqlQuery query;
    query.exec("PRAGMA foreign_keys = ON;");
    query.prepare("DELETE FROM faculty WHERE id = :id");
    query.bindValue(":id", facultyId);
    return query.exec();
}

QList<Faculty> FacultyRepository::getFacultyList(const QString &deptScope, int specificFacultyId) {
    QList<Faculty> list;
    QString sql = "SELECT id, name, department, designation, max_hours FROM faculty WHERE 1=1";
    if (deptScope != "All Departments") {
        sql += " AND department = :dept";
    }
    if (specificFacultyId > 0) {
        sql += " AND id = :fid";
    }
    sql += " ORDER BY name ASC";

    QSqlQuery query;
    query.prepare(sql);
    if (deptScope != "All Departments") query.bindValue(":dept", deptScope);
    if (specificFacultyId > 0) query.bindValue(":fid", specificFacultyId);

    if (query.exec()) {
        while (query.next()) {
            Faculty f;
            f.id = query.value(0).toInt();
            f.name = query.value(1).toString();
            f.department = query.value(2).toString();
            f.designation = query.value(3).toString();
            f.maxHours = query.value(4).toDouble();
            list.append(f);
        }
    }
    return list;
}

QStringList FacultyRepository::getDistinctDepartments() {
    QStringList depts;
    QSqlQuery query("SELECT DISTINCT department FROM faculty ORDER BY department ASC");
    while (query.next()) {
        depts << query.value(0).toString();
    }
    return depts;
}
