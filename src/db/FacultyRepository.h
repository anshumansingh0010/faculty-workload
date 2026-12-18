#ifndef FACULTYREPOSITORY_H
#define FACULTYREPOSITORY_H

#include "models/Models.h"
#include <QList>
#include <QStringList>

class FacultyRepository {
public:
    static bool addFaculty(const QString &name, const QString &department,
                           const QString &designation, double maxHours);
    static bool updateFaculty(int facultyId, const QString &name,
                              const QString &department, const QString &designation,
                              double maxHours);
    static bool deleteFaculty(int facultyId);
    static QList<Faculty> getFacultyList(const QString &deptScope = "All Departments",
                                         int specificFacultyId = -1);
    static QStringList getDistinctDepartments();
};

#endif // FACULTYREPOSITORY_H
