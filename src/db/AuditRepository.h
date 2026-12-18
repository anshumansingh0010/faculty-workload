#ifndef AUDITREPOSITORY_H
#define AUDITREPOSITORY_H

#include "models/Models.h"
#include <QList>
#include <QString>

class AuditRepository {
public:
    static void logAudit(const QString &username, const QString &role,
                         const QString &action, const QString &details);
    static QList<AuditEntry> getAuditLogs(int limit = 150);
};

#endif // AUDITREPOSITORY_H
