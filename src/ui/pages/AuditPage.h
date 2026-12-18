#ifndef AUDITPAGE_H
#define AUDITPAGE_H

#include <QTableWidget>
#include <QWidget>

class AuditPage : public QWidget {
    Q_OBJECT
public:
    explicit AuditPage(QWidget *parent = nullptr);
    void refresh();

private:
    QTableWidget *auditTable;
};

#endif // AUDITPAGE_H
