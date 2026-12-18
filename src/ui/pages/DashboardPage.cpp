#include "DashboardPage.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"
#include "db/FacultyRepository.h"
#include "services/WorkloadService.h"
#include "ui/ThemeManager.h"
#include "ui/widgets/DepartmentChartWidget.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QProgressBar>
#include <QVBoxLayout>

DashboardPage::DashboardPage(const UserAccount &user, QWidget *parent)
    : QWidget(parent), m_user(user) {
    auto *p0Layout = new QVBoxLayout(this);
    p0Layout->setContentsMargins(0, 0, 0, 0);
    p0Layout->setSpacing(12);

    auto *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);

    auto makeKpiCard = [&](const QString &title, QLabel *&valLabel, const QString &accentColor) {
        auto *card = new QFrame();
        card->setProperty("class", "Card");
        auto *cl = new QVBoxLayout(card);
        cl->setContentsMargins(14, 12, 14, 12);
        auto *t = new QLabel(title);
        t->setStyleSheet("color: #64748B; font-size: 11px; font-weight: bold;");
        valLabel = new QLabel("0");
        valLabel->setStyleSheet(QString("color: %1; font-size: 22px; font-weight: bold;").arg(accentColor));
        cl->addWidget(t);
        cl->addWidget(valLabel);
        kpiRow->addWidget(card);
    };

    makeKpiCard("ACTIVE FACULTY", kpiFacultyValue, "#2563EB");
    makeKpiCard("AVG UTILIZATION", kpiAvgUtilValue, "#2563EB");
    makeKpiCard("OVERLOADED FACULTY", kpiOverloadValue, "#DC2626");
    makeKpiCard("PENDING REQUESTS", kpiPendingReqValue, "#D97706");
    p0Layout->addLayout(kpiRow);

    auto *chartCard = new QFrame();
    chartCard->setProperty("class", "Card");
    auto *chartLayout = new QVBoxLayout(chartCard);
    chartLayout->setContentsMargins(8, 8, 8, 8);
    deptChart = new DepartmentChartWidget();
    chartLayout->addWidget(deptChart);
    p0Layout->addWidget(chartCard);

    auto *p0Split = new QHBoxLayout();
    p0Split->setSpacing(12);

    facultyRegGroup = new QGroupBox("Register New Faculty");
    facultyRegGroup->setFixedWidth(300);
    auto *facForm = new QFormLayout(facultyRegGroup);

    facultyNameEdit = new QLineEdit();
    facultyNameEdit->setPlaceholderText("e.g., Dr. Priya Nair");

    departmentCombo = new QComboBox();
    departmentCombo->setEditable(true);

    designationCombo = new QComboBox();
    designationCombo->addItems({"Professor", "Associate Professor", "Assistant Professor", "Lecturer"});

    maxHoursSpin = new QDoubleSpinBox();
    maxHoursSpin->setRange(1.0, 40.0);
    maxHoursSpin->setValue(16.0);
    maxHoursSpin->setSuffix(" hrs/wk");

    auto *addFacultyBtn = new QPushButton("Add Faculty Member");
    addFacultyBtn->setProperty("class", "PrimaryBtn");

    facForm->addRow("Name:", facultyNameEdit);
    facForm->addRow("Department:", departmentCombo);
    facForm->addRow("Designation:", designationCombo);
    facForm->addRow("Max Load:", maxHoursSpin);
    facForm->addRow(addFacultyBtn);

    auto *sumRight = new QVBoxLayout();
    summaryTable = new QTableWidget();
    summaryTable->setColumnCount(8);
    summaryTable->setHorizontalHeaderLabels({
        "Faculty Name", "Department", "Designation", "Courses",
        "Raw Hrs", "Eff. Hrs", "Max Cap", "Utilization & Status"
    });
    summaryTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    summaryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    summaryTable->setSelectionMode(QAbstractItemView::SingleSelection);
    summaryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *sumActions = new QHBoxLayout();
    editFacultyBtn = new QPushButton("Edit Selected Faculty");
    editFacultyBtn->setProperty("class", "SecondaryBtn");
    deleteFacultyBtn = new QPushButton("Remove Selected Faculty");
    deleteFacultyBtn->setProperty("class", "DangerBtn");
    sumActions->addWidget(editFacultyBtn);
    sumActions->addWidget(deleteFacultyBtn);
    sumActions->addStretch();

    sumRight->addWidget(summaryTable);
    sumRight->addLayout(sumActions);

    p0Split->addWidget(facultyRegGroup);
    p0Split->addLayout(sumRight, 1);
    p0Layout->addLayout(p0Split, 1);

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
    kpiPendingReqValue->setText(QString::number(count));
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
    double sumMax = 0.0;

    for (int i = 0; i < summaries.size(); ++i) {
        const auto &ws = summaries[i];
        sumEff += ws.effectiveHours;
        sumMax += ws.effectiveCapacity;

        const double util = (ws.effectiveCapacity > 0) ? (ws.effectiveHours / ws.effectiveCapacity) * 100.0 : 0.0;
        QString statusText;
        QString barColor;

        if (ws.effectiveHours > ws.effectiveCapacity) {
            statusText = "OVERLOADED";
            barColor = "#DC2626";
            overloadedCount++;
        } else if (ws.effectiveHours >= 0.8 * ws.effectiveCapacity) {
            statusText = "Optimal";
            barColor = "#16A34A";
        } else {
            statusText = "Underloaded";
            barColor = "#2563EB";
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

        const bool dark = (ThemeManager::currentTheme() == ThemeManager::Theme::Dark);
        const QString barBg = dark ? "#1E293B" : "#F8FAFC";
        const QString barBorder = dark ? "#334155" : "#CBD5E1";
        const QString barText = dark ? "#F8FAFC" : "#0F172A";

        auto *bar = new QProgressBar();
        bar->setRange(0, 100);
        bar->setValue(qMin(100, static_cast<int>(util)));
        bar->setFormat(QString("%1% (%2)").arg(util, 0, 'f', 0).arg(statusText));
        bar->setAlignment(Qt::AlignCenter);
        bar->setStyleSheet(QString(
            "QProgressBar { border: 1px solid %2; border-radius: 5px; text-align: center; font-weight: bold; background: %3; color: %4; }"
            "QProgressBar::chunk { background-color: %1; border-radius: 4px; }"
        ).arg(barColor, barBorder, barBg, barText));

        summaryTable->setCellWidget(i, 7, bar);
    }

    const double avgUtil = (sumMax > 0) ? (sumEff / sumMax) * 100.0 : 0.0;
    kpiFacultyValue->setText(QString::number(summaries.size()));
    kpiAvgUtilValue->setText(QString("%1%").arg(avgUtil, 0, 'f', 1));
    kpiOverloadValue->setText(QString::number(overloadedCount));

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
    const double currentMax = summaryTable->item(row, 6)->text().toDouble();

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
