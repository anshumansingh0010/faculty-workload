#include "AuditRepository.h"
#include <QDateTime>
#include <QSqlQuery>

void AuditRepository::logAudit(const QString &username, const QString &role,
                               const QString &action, const QString &details) {
    QSqlQuery query;
    query.prepare("INSERT INTO audit_logs (timestamp, username, role, action, details) "
                  "VALUES (:ts, :uname, :role, :act, :det)");
    query.bindValue(":ts", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    query.bindValue(":uname", username);
    query.bindValue(":role", role);
    query.bindValue(":act", action);
    query.bindValue(":det", details);
    query.exec();
}

QList<AuditEntry> AuditRepository::getAuditLogs(int limit) {
    QList<AuditEntry> logs;
    QSqlQuery query;
    query.prepare("SELECT id, timestamp, username, role, action, details "
                  "FROM audit_logs ORDER BY id DESC LIMIT :lim");
    query.bindValue(":lim", limit);
    if (query.exec()) {
        while (query.next()) {
            AuditEntry e;
            e.id = query.value(0).toInt();
            e.timestamp = query.value(1).toString();
            e.username = query.value(2).toString();
            e.role = query.value(3).toString();
            e.action = query.value(4).toString();
            e.details = query.value(5).toString();
            logs.append(e);
        }
    }
    return logs;
}
