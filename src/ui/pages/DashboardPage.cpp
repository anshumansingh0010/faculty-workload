#include "DashboardPage.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"
#include "db/FacultyRepository.h"
#include "services/WorkloadService.h"
#include "ui/widgets/DepartmentChartWidget.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QSplitter>
#include <QTabWidget>
#include <QVBoxLayout>

DashboardPage::DashboardPage(const UserAccount &user, QWidget *parent)
    : QWidget(parent), m_user(user) {
    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(10);

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);

    // ========================================================================
    // LEFT PANE (~32%): STACKED COMPACT FORM
    // ========================================================================
    auto *leftPane = new QWidget();
    auto *leftLayout = new QVBoxLayout(leftPane);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(8);

    facultyRegGroup = new QGroupBox("Register Faculty Member");
    auto *facForm = new QFormLayout(facultyRegGroup);
    facForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    facForm->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    facForm->setSpacing(8);

    facultyNameEdit = new QLineEdit();
    facultyNameEdit->setPlaceholderText("e.g., Dr. Priya Nair");

    departmentCombo = new QComboBox();
    departmentCombo->setEditable(true);
    departmentCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    designationCombo = new QComboBox();
    designationCombo->addItems({"Professor", "Associate Professor", "Assistant Professor", "Lecturer"});
    designationCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    maxHoursSpin = new QDoubleSpinBox();
    maxHoursSpin->setRange(1.0, 40.0);
    maxHoursSpin->setValue(16.0);
    maxHoursSpin->setSuffix(" hrs/wk");
    maxHoursSpin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto *addFacultyBtn = new QPushButton("Register Faculty");
    addFacultyBtn->setProperty("class", "PrimaryBtn");
    addFacultyBtn->setCursor(Qt::PointingHandCursor);

    facForm->addRow("Name:", facultyNameEdit);
    facForm->addRow("Department:", departmentCombo);
    facForm->addRow("Designation:", designationCombo);
    facForm->addRow("Max Load:", maxHoursSpin);
    facForm->addRow("", addFacultyBtn);

    leftLayout->addWidget(facultyRegGroup);
    leftLayout->addStretch();

    // ========================================================================
    // RIGHT PANE (~68%): SUMMARY STATUS LINE + NATIVE FOLDER TABS + TABLE
    // ========================================================================
    auto *rightPane = new QWidget();
    auto *rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(6);

    statusLineLabel = new QLabel("Showing Faculty: 0  |  Overloaded: 0  |  Pending Requests: 0  |  Total Effective Load: 0.0 hrs/wk");
    statusLineLabel->setProperty("class", "StatusLine");
    rightLayout->addWidget(statusLineLabel);

    auto *tabs = new QTabWidget();

    // Tab 1: Workload Summary Table
    auto *summaryTab = new QWidget();
    auto *sumTabLayout = new QVBoxLayout(summaryTab);
    sumTabLayout->setContentsMargins(4, 4, 4, 4);
    sumTabLayout->setSpacing(6);

    summaryTable = new QTableWidget();
    summaryTable->setColumnCount(8);
    summaryTable->setHorizontalHeaderLabels({
        "Faculty Name", "Department", "Designation", "Courses",
        "Raw Hrs", "Eff. Hrs", "Max Cap", "Utilization & Status"
    });
    auto *hdr = summaryTable->horizontalHeader();
    hdr->setSectionResizeMode(0, QHeaderView::Stretch);
    hdr->setSectionResizeMode(1, QHeaderView::Stretch);
    hdr->setSectionResizeMode(2, QHeaderView::Interactive);
    summaryTable->setColumnWidth(2, 135);
    hdr->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(7, QHeaderView::Fixed);
    summaryTable->setColumnWidth(7, 170);
    hdr->setMinimumSectionSize(65);

    summaryTable->verticalHeader()->setVisible(false);
    summaryTable->setShowGrid(true);
    summaryTable->setAlternatingRowColors(true);
    summaryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    summaryTable->setSelectionMode(QAbstractItemView::SingleSelection);
    summaryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *sumActions = new QHBoxLayout();
    editFacultyBtn = new QPushButton("Edit Selected");
    editFacultyBtn->setProperty("class", "SecondaryBtn");
    editFacultyBtn->setCursor(Qt::PointingHandCursor);
    deleteFacultyBtn = new QPushButton("Remove Selected");
    deleteFacultyBtn->setProperty("class", "DangerBtn");
    deleteFacultyBtn->setCursor(Qt::PointingHandCursor);
    sumActions->addWidget(editFacultyBtn);
    sumActions->addWidget(deleteFacultyBtn);
    sumActions->addStretch();

    sumTabLayout->addWidget(summaryTable, 1);
    sumTabLayout->addLayout(sumActions);

    // Tab 2: Department Utilization Chart
    auto *chartTab = new QWidget();
    auto *chartTabLayout = new QVBoxLayout(chartTab);
    chartTabLayout->setContentsMargins(6, 6, 6, 6);
    deptChart = new DepartmentChartWidget();
    chartTabLayout->addWidget(deptChart);

    tabs->addTab(summaryTab, "Workload Summary");
    tabs->addTab(chartTab, "Department Utilization");

    rightLayout->addWidget(tabs, 1);

    splitter->addWidget(leftPane);
    splitter->addWidget(rightPane);
    splitter->setStretchFactor(0, 32);
    splitter->setStretchFactor(1, 68);
    splitter->setSizes({340, 760});

    rootLayout->addWidget(splitter);

    connect(addFacultyBtn, &QPushButton::clicked, this, &DashboardPage::onAddFaculty);
    connect(editFacultyBtn, &QPushButton::clicked, this, &DashboardPage::onEditFaculty);
    connect(deleteFacultyBtn, &QPushButton::clicked, this, &DashboardPage::onDeleteFaculty);

    applyRbac();
}

void DashboardPage::applyRbac() {
    if (m_user.role == "HOD") {
        departmentCombo->clear();
        departmentCombo->addItem(m_user.department);
        departmentCombo->setEnabled(false);
    } else if (m_user.role == "Faculty") {
        facultyRegGroup->hide();
        editFacultyBtn->hide();
        deleteFacultyBtn->hide();
    }
}

void DashboardPage::setPendingRequestsCount(int count) {
    m_pendingRequests = count;
    updateStatusLine();
}

void DashboardPage::updateStatusLine() {
    statusLineLabel->setText(
        QString("Showing Faculty: %1  |  Overloaded: %2  |  Pending Requests: %3  |  Total Effective Load: %4 hrs/wk")
            .arg(m_facultyCount)
            .arg(m_overloadedCount)
            .arg(m_pendingRequests)
            .arg(m_totalEffectiveHours, 0, 'f', 1)
    );
}

void DashboardPage::refresh(const QString &semesterFilter, const QString &deptFilter, const QString &searchQuery) {
    if (m_user.role != "HOD") {
        const QString prevDept = departmentCombo->currentText();
        departmentCombo->clear();
        for (const auto &d : CatalogRepository::getDepartments()) {
            departmentCombo->addItem(d.name);
        }
        if (!prevDept.isEmpty()) departmentCombo->setCurrentText(prevDept);
    }

    const QString effectiveDept = (m_user.role == "HOD") ? m_user.department : deptFilter;
    const int specificFid = (m_user.role == "Faculty") ? m_user.facultyId : -1;

    const auto summaries = WorkloadService::getWorkloadSummaries(
        semesterFilter, effectiveDept, searchQuery, specificFid
    );

    summaryTable->setRowCount(summaries.size());

    int overloadedCount = 0;
    double sumEff = 0.0;

    for (int i = 0; i < summaries.size(); ++i) {
        const auto &ws = summaries[i];
        sumEff += ws.effectiveHours;

        const double util = (ws.effectiveCapacity > 0) ? (ws.effectiveHours / ws.effectiveCapacity) * 100.0 : 0.0;
        QString statusText;
        QString pillBg;
        QString pillFg;

        if (ws.effectiveHours > ws.effectiveCapacity) {
            statusText = "Overloaded";
            pillBg = "#FEF2F2";
            pillFg = "#B91C1C";
            overloadedCount++;
        } else if (ws.effectiveHours >= 0.8 * ws.effectiveCapacity) {
            statusText = "Optimal";
            pillBg = "#F0FDF4";
            pillFg = "#15803D";
        } else {
            statusText = "Underloaded";
            pillBg = "#EFF6FF";
            pillFg = "#1D4ED8";
        }

        auto *nameItem = new QTableWidgetItem(ws.name);
        nameItem->setData(Qt::UserRole, ws.facultyId);

        summaryTable->setItem(i, 0, nameItem);
        summaryTable->setItem(i, 1, new QTableWidgetItem(ws.department));
        summaryTable->setItem(i, 2, new QTableWidgetItem(ws.designation));
        summaryTable->setItem(i, 3, new QTableWidgetItem(QString::number(ws.courseCount)));
        summaryTable->setItem(i, 4, new QTableWidgetItem(QString::number(ws.rawHours, 'f', 1)));
        summaryTable->setItem(i, 5, new QTableWidgetItem(QString::number(ws.effectiveHours, 'f', 2)));

        auto *capItem = new QTableWidgetItem(
            ws.approvedReductionHours > 0.0
                ? QString("%1 (%2 - %3)").arg(ws.effectiveCapacity, 0, 'f', 1)
                                         .arg(ws.maxHours, 0, 'f', 1)
                                         .arg(ws.approvedReductionHours, 0, 'f', 1)
                : QString::number(ws.effectiveCapacity, 'f', 1)
        );
        if (ws.approvedReductionHours > 0.0) {
            capItem->setToolTip(QString("Base capacity %1 hrs - %2 hrs approved reduction")
                                   .arg(ws.maxHours, 0, 'f', 1)
                                   .arg(ws.approvedReductionHours, 0, 'f', 1));
        }
        summaryTable->setItem(i, 6, capItem);

        auto *statusCell = new QWidget();
        statusCell->setStyleSheet("background: transparent;");
        auto *statusLayout = new QHBoxLayout(statusCell);
        statusLayout->setContentsMargins(6, 2, 6, 2);
        statusLayout->setSpacing(6);

        auto *pctLabel = new QLabel(QString("%1%").arg(util, 0, 'f', 0));
        pctLabel->setStyleSheet("color: #1E293B; font-weight: 600; font-size: 12px; background: transparent;");
        pctLabel->setMinimumWidth(34);

        auto *pillLabel = new QLabel(statusText);
        pillLabel->setAlignment(Qt::AlignCenter);
        pillLabel->setStyleSheet(QString(
            "background-color: %1; color: %2; border-radius: 9px; "
            "padding: 2px 8px; font-size: 11px; font-weight: 600;"
        ).arg(pillBg, pillFg));

        statusLayout->addWidget(pctLabel);
        statusLayout->addWidget(pillLabel);
        statusLayout->addStretch();

        summaryTable->setRowHeight(i, 32);
        summaryTable->setCellWidget(i, 7, statusCell);
    }

    m_facultyCount = summaries.size();
    m_overloadedCount = overloadedCount;
    m_totalEffectiveHours = sumEff;
    updateStatusLine();

    deptChart->setStats(WorkloadService::getDepartmentStats(semesterFilter, effectiveDept));
}

void DashboardPage::onAddFaculty() {
    const QString name = facultyNameEdit->text().trimmed();
    const QString dept = (m_user.role == "HOD") ? m_user.department : departmentCombo->currentText().trimmed();
    const QString desig = designationCombo->currentText().trimmed();
    const double maxHrs = maxHoursSpin->value();

    if (name.isEmpty() || dept.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Faculty name and department are required.");
        return;
    }

    if (FacultyRepository::addFaculty(name, dept, desig, maxHrs)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "ADD_FACULTY",
                                  QString("Registered %1 (%2, Max %3 hrs)").arg(name, dept).arg(maxHrs));
        facultyNameEdit->clear();
        emit dataChanged();
    }
}

void DashboardPage::onEditFaculty() {
    if (m_user.role == "Faculty") return;
    const int row = summaryTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", "Select a faculty member to edit.");
        return;
    }

    const int facultyId = summaryTable->item(row, 0)->data(Qt::UserRole).toInt();
    const QString currentName = summaryTable->item(row, 0)->text();
    const QString currentDept = summaryTable->item(row, 1)->text();
    const QString currentDesig = summaryTable->item(row, 2)->text();
    const double currentMax = summaryTable->item(row, 6)->text().split(" ").first().toDouble();

    QDialog dialog(this);
    dialog.setWindowTitle("Edit Faculty Profile");
    QFormLayout form(&dialog);

    QLineEdit nameEdit(currentName);
    QLineEdit deptEdit(currentDept);
    if (m_user.role == "HOD") deptEdit.setEnabled(false);

    QComboBox desigBox;
    desigBox.addItems({"Professor", "Associate Professor", "Assistant Professor", "Lecturer"});
    desigBox.setCurrentText(currentDesig);

    QDoubleSpinBox maxSpin;
    maxSpin.setRange(1.0, 40.0);
    maxSpin.setValue(currentMax);

    form.addRow("Full Name:", &nameEdit);
    form.addRow("Department:", &deptEdit);
    form.addRow("Designation:", &desigBox);
    form.addRow("Max Capacity:", &maxSpin);

    QDialogButtonBox btns(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form.addRow(&btns);
    connect(&btns, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&btns, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted && !nameEdit.text().trimmed().isEmpty()) {
        FacultyRepository::updateFaculty(facultyId, nameEdit.text().trimmed(), deptEdit.text().trimmed(),
                                         desigBox.currentText(), maxSpin.value());
        AuditRepository::logAudit(m_user.username, m_user.role, "EDIT_FACULTY",
                                  QString("Updated %1 (Max %2 hrs)").arg(nameEdit.text().trimmed()).arg(maxSpin.value()));
        emit dataChanged();
    }
}

void DashboardPage::onDeleteFaculty() {
    const int row = summaryTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", "Select a faculty row to remove.");
        return;
    }

    const int facultyId = summaryTable->item(row, 0)->data(Qt::UserRole).toInt();
    const QString name = summaryTable->item(row, 0)->text();

    if (QMessageBox::question(this, "Confirm Removal",
                              QString("Remove '%1' and all scheduled courses?").arg(name)) == QMessageBox::Yes) {
        FacultyRepository::deleteFaculty(facultyId);
        AuditRepository::logAudit(m_user.username, m_user.role, "DELETE_FACULTY", "Removed faculty: " + name);
        emit dataChanged();
    }
}
