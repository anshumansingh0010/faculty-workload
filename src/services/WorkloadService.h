#ifndef WORKLOADSERVICE_H
#define WORKLOADSERVICE_H

#include "models/Models.h"
#include <QList>
#include <QString>

class WorkloadService {
public:
    static QList<WorkloadSummary> getWorkloadSummaries(const QString &semesterFilter = "All Semesters",
                                                       const QString &deptFilter = "All Departments",
                                                       const QString &searchQuery = "",
                                                       int specificFacultyId = -1);

    static QList<DepartmentStat> getDepartmentStats(const QString &semesterFilter = "All Semesters",
                                                    const QString &deptFilter = "All Departments");
};

#endif // WORKLOADSERVICE_H
