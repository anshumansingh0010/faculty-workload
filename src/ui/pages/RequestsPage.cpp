#include "RequestsPage.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"
#include "db/RequestRepository.h"
#include "ui/ThemeManager.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QVBoxLayout>

RequestsPage::RequestsPage(const UserAccount &user, QWidget *parent)
    : QWidget(parent), m_user(user) {
    auto *p3Layout = new QHBoxLayout(this);
    p3Layout->setContentsMargins(0, 0, 0, 0);
    p3Layout->setSpacing(12);

    auto *reqFormGroup = new QGroupBox("Submit Workload / Leave Request");
    reqFormGroup->setFixedWidth(330);
    auto *reqForm = new QFormLayout(reqFormGroup);

    reqFacultyCombo = new QComboBox();
    reqTypeCombo = new QComboBox();
    reqTypeCombo->addItems({
        "Course Load Relief",
        "Conference / Academic Leave",
        "Research Grant Buyout",
        "Extra Teaching Credit"
    });

    reqSemesterCombo = new QComboBox();
    reqImpactCombo = new QComboBox();
    reqImpactCombo->addItem("Reduce Effective Capacity", "ReduceCapacity");
    reqImpactCombo->addItem("Informational Only", "InfoOnly");

    reqHoursSpin = new QDoubleSpinBox();
    reqHoursSpin->setRange(0.5, 20.0);
    reqHoursSpin->setSingleStep(0.5);
    reqHoursSpin->setValue(2.0);
    reqHoursSpin->setSuffix(" hrs/wk");

    reqReasonEdit = new QTextEdit();
    reqReasonEdit->setPlaceholderText("Provide justification, dates, or substitute arrangement...");
    reqReasonEdit->setMaximumHeight(110);

    auto *submitReqBtn = new QPushButton("Submit Request");
    submitReqBtn->setProperty("class", "PrimaryBtn");

    reqForm->addRow("Faculty:", reqFacultyCombo);
    reqForm->addRow("Request Type:", reqTypeCombo);
    reqForm->addRow("Semester:", reqSemesterCombo);
    reqForm->addRow("Capacity Impact:", reqImpactCombo);
    reqForm->addRow("Hours Impact:", reqHoursSpin);
    reqForm->addRow("Justification:", reqReasonEdit);
    reqForm->addRow(submitReqBtn);

    auto *p3Right = new QVBoxLayout();
    requestsTable = new QTableWidget();
    requestsTable->setColumnCount(8);
    requestsTable->setHorizontalHeaderLabels({
        "Faculty", "Department", "Request Type", "Semester", "Hours", "Reason", "Status", "Reviewed By"
    });
    requestsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    requestsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    requestsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    requestsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *reqActionRow = new QHBoxLayout();
    approveReqBtn = new QPushButton("Approve Selected Request");
    approveReqBtn->setProperty("class", "SuccessBtn");
    rejectReqBtn = new QPushButton("Reject Selected Request");
    rejectReqBtn->setProperty("class", "DangerBtn");

    reqActionRow->addWidget(approveReqBtn);
    reqActionRow->addWidget(rejectReqBtn);
    reqActionRow->addStretch();

    p3Right->addWidget(requestsTable);
    p3Right->addLayout(reqActionRow);

    p3Layout->addWidget(reqFormGroup);
    p3Layout->addLayout(p3Right, 1);

    if (m_user.role == "Faculty") {
        approveReqBtn->hide();
        rejectReqBtn->hide();
    }

    connect(submitReqBtn, &QPushButton::clicked, this, &RequestsPage::onSubmitRequest);
    connect(approveReqBtn, &QPushButton::clicked, this, &RequestsPage::onApproveRequest);
    connect(rejectReqBtn, &QPushButton::clicked, this, &RequestsPage::onRejectRequest);
}

int RequestsPage::refresh(const QString &deptFilter, const QList<Faculty> &scopedFaculty) {
    const QString prevSem = reqSemesterCombo->currentText();
    reqSemesterCombo->blockSignals(true);
    reqSemesterCombo->clear();
    reqSemesterCombo->addItem("All Semesters");
    for (const auto &s : CatalogRepository::getSemesters(true)) {
        reqSemesterCombo->addItem(s.name);
    }
    const int semIdx = reqSemesterCombo->findText(prevSem);
    if (semIdx >= 0) reqSemesterCombo->setCurrentIndex(semIdx);
    reqSemesterCombo->blockSignals(false);

    const int prev = reqFacultyCombo->currentData().toInt();
    reqFacultyCombo->blockSignals(true);
    reqFacultyCombo->clear();
    for (const auto &f : scopedFaculty) {
        reqFacultyCombo->addItem(QString("%1 (%2)").arg(f.name, f.department), f.id);
    }
    const int idx = reqFacultyCombo->findData(prev);
    if (idx >= 0) reqFacultyCombo->setCurrentIndex(idx);
    reqFacultyCombo->blockSignals(false);
    if (m_user.role == "Faculty") reqFacultyCombo->setEnabled(false);

    const QString effectiveDept = (m_user.role == "HOD") ? m_user.department : deptFilter;
    const int specificFid = (m_user.role == "Faculty") ? m_user.facultyId : -1;

    const auto reqs = RequestRepository::getAdjustmentRequests(effectiveDept, specificFid);
    requestsTable->setRowCount(reqs.size());

    int pendingCount = 0;
    for (int i = 0; i < reqs.size(); ++i) {
        const auto &r = reqs[i];
        if (r.status == "Pending") pendingCount++;

        auto *facItem = new QTableWidgetItem(r.facultyName);
        facItem->setData(Qt::UserRole, r.id);

        auto *statusItem = new QTableWidgetItem(r.status);
        statusItem->setTextAlignment(Qt::AlignCenter);
        const bool dark = (ThemeManager::currentTheme() == ThemeManager::Theme::Dark);
        if (r.status == "Approved") {
            statusItem->setBackground(QBrush(QColor(dark ? "#14532D" : "#DCFCE7")));
            statusItem->setForeground(QBrush(QColor(dark ? "#BBF7D0" : "#166534")));
        } else if (r.status == "Rejected") {
            statusItem->setBackground(QBrush(QColor(dark ? "#7F1D1D" : "#FEE2E2")));
            statusItem->setForeground(QBrush(QColor(dark ? "#FECACA" : "#991B1B")));
        } else {
            statusItem->setBackground(QBrush(QColor(dark ? "#78350F" : "#FEF3C7")));
            statusItem->setForeground(QBrush(QColor(dark ? "#FDE68A" : "#92400E")));
        }

        requestsTable->setItem(i, 0, facItem);
        requestsTable->setItem(i, 1, new QTableWidgetItem(r.department));
        requestsTable->setItem(i, 2, new QTableWidgetItem(r.requestType));
        requestsTable->setItem(i, 3, new QTableWidgetItem(r.semester));
        requestsTable->setItem(i, 4, new QTableWidgetItem(QString::number(r.requestedHours, 'f', 1) + " hrs"));
        requestsTable->setItem(i, 5, new QTableWidgetItem(r.reason));
        requestsTable->setItem(i, 6, statusItem);
        requestsTable->setItem(i, 7, new QTableWidgetItem(r.reviewedBy));
    }

    return pendingCount;
}

void RequestsPage::onSubmitRequest() {
    if (reqFacultyCombo->count() == 0) return;

    const int facultyId = (m_user.role == "Faculty") ? m_user.facultyId : reqFacultyCombo->currentData().toInt();
    const QString type = reqTypeCombo->currentText();
    const QString sem = reqSemesterCombo->currentText();
    const QString mode = reqImpactCombo->currentData().toString();
    const double hours = reqHoursSpin->value();
    const QString reason = reqReasonEdit->toPlainText().trimmed();

    if (reason.isEmpty()) {
        QMessageBox::warning(this, "Missing Reason", "Please enter a justification for this request.");
        return;
    }

    if (RequestRepository::submitAdjustmentRequest(facultyId, type, hours, reason, sem, mode)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "SUBMIT_REQUEST",
                                  QString("Submitted %1 (%2 hrs, %3)").arg(type).arg(hours).arg(sem));
        reqReasonEdit->clear();
        emit dataChanged();
        QMessageBox::information(this, "Request Submitted", "Your workload adjustment request is now pending review.");
    }
}

void RequestsPage::onApproveRequest() {
    const int row = requestsTable->currentRow();
    if (row < 0) return;
    const int reqId = requestsTable->item(row, 0)->data(Qt::UserRole).toInt();
    QString err;
    if (RequestRepository::updateRequestStatus(reqId, "Approved", m_user, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "APPROVE_REQUEST", QString("Approved request #%1").arg(reqId));
        emit dataChanged();
    } else {
        QMessageBox::warning(this, "Cannot Approve", err);
    }
}

void RequestsPage::onRejectRequest() {
    const int row = requestsTable->currentRow();
    if (row < 0) return;
    const int reqId = requestsTable->item(row, 0)->data(Qt::UserRole).toInt();
    QString err;
    if (RequestRepository::updateRequestStatus(reqId, "Rejected", m_user, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "REJECT_REQUEST", QString("Rejected request #%1").arg(reqId));
        emit dataChanged();
    } else {
        QMessageBox::warning(this, "Cannot Reject", err);
    }
}
