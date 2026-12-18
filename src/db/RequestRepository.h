#ifndef REQUESTREPOSITORY_H
#define REQUESTREPOSITORY_H

#include "models/Models.h"
#include <QList>
#include <QString>

class RequestRepository {
public:
    static bool submitAdjustmentRequest(int facultyId, const QString &requestType,
                                        double requestedHours, const QString &reason,
                                        const QString &semester = "All Semesters",
                                        const QString &impactMode = "ReduceCapacity");
    static bool updateRequestStatus(int requestId, const QString &newStatus,
                                    const UserAccount &reviewer, QString &errorMsg);
    static QList<AdjustmentRequest> getAdjustmentRequests(const QString &deptFilter = "All Departments",
                                                          int specificFacultyId = -1,
                                                          const QString &semesterFilter = "All Semesters");
};

#endif // REQUESTREPOSITORY_H
