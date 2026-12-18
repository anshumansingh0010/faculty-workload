#include "AuditPage.h"
#include "db/AuditRepository.h"

#include <QHeaderView>
#include <QVBoxLayout>

AuditPage::AuditPage(QWidget *parent) : QWidget(parent) {
    auto *p5Layout = new QVBoxLayout(this);
    p5Layout->setContentsMargins(0, 0, 0, 0);

    auditTable = new QTableWidget();
    auditTable->setColumnCount(5);
    auditTable->setHorizontalHeaderLabels({
        "Timestamp", "Username", "Role", "Action", "Event Details"
    });
    auditTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    auditTable->horizontalHeader()->setStretchLastSection(true);
    auditTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    p5Layout->addWidget(auditTable);
}

void AuditPage::refresh() {
    const auto logs = AuditRepository::getAuditLogs();
    auditTable->setRowCount(logs.size());

    for (int i = 0; i < logs.size(); ++i) {
        const auto &e = logs[i];
        auditTable->setItem(i, 0, new QTableWidgetItem(e.timestamp));
        auditTable->setItem(i, 1, new QTableWidgetItem(e.username));
        auditTable->setItem(i, 2, new QTableWidgetItem(e.role));
        auditTable->setItem(i, 3, new QTableWidgetItem(e.action));
        auditTable->setItem(i, 4, new QTableWidgetItem(e.details));
    }
}
