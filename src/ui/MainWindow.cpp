#include "MainWindow.h"
#include "ChangePasswordDialog.h"
#include "LoginView.h"
#include "PdfReportService.h"
#include "ThemeManager.h"
#include "db/AssignmentRepository.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"
#include "db/DatabaseManager.h"
#include "db/FacultyRepository.h"
#include "services/ExportImportService.h"
#include "services/WorkloadService.h"
#include "pages/AdminUsersPage.h"
#include "pages/AuditPage.h"
#include "pages/CatalogPage.h"
#include "pages/DashboardPage.h"
#include "pages/RequestsPage.h"
#include "pages/SchedulerPage.h"
#include "pages/TimetablePage.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Academic Workload & Timetable ERP v4.0");
    resize(1380, 840);
    setWindowState(Qt::WindowMaximized);

    rootStack = new QStackedWidget(this);
    setCentralWidget(rootStack);

    loginView = new LoginView(this);
    rootStack->addWidget(loginView);
    rootStack->setCurrentWidget(loginView);

    connect(loginView, &LoginView::authenticated, this, &MainWindow::onUserAuthenticated);
}

void MainWindow::onUserAuthenticated(const UserAccount &user) {
    m_user = user;
    m_sidebarCollapsed = false;

    if (workspaceWidget) {
        rootStack->removeWidget(workspaceWidget);
        workspaceWidget->deleteLater();
        workspaceWidget = nullptr;
    }

    workspaceWidget = buildWorkspaceUi(m_user);
    rootStack->addWidget(workspaceWidget);
    applyRbacPolicies();
    refreshAll();
    rootStack->setCurrentWidget(workspaceWidget);
}

QWidget* MainWindow::buildWorkspaceUi(const UserAccount &user) {
    auto *container = new QWidget(this);
    auto *outerLayout = new QVBoxLayout(container);
    outerLayout->setSpacing(0);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    // ========================================================================
    // TOP UTILITY BAR
    // ========================================================================
    auto *topBar = new QFrame();
    topBar->setObjectName("TopBar");
    topBar->setFixedHeight(46);
    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(10, 6, 12, 6);
    topLayout->setSpacing(8);

    auto *hamburgerBtn = new QPushButton("☰");
    hamburgerBtn->setProperty("class", "SecondaryBtn");
    hamburgerBtn->setFixedSize(32, 28);
    hamburgerBtn->setToolTip("Toggle navigation sidebar");
    hamburgerBtn->setCursor(Qt::PointingHandCursor);

    auto *brandLabel = new QLabel("ACADEMIC ERP");
    brandLabel->setStyleSheet("color: #1E293B; font-size: 13px; font-weight: 700; letter-spacing: 0.5px;");

    semesterFilterCombo = new QComboBox();
    semesterFilterCombo->addItem("All Semesters");
    semesterFilterCombo->setMinimumWidth(130);

    deptFilterCombo = new QComboBox();
    deptFilterCombo->addItem("All Departments");
    deptFilterCombo->setMinimumWidth(150);

    searchEdit = new QLineEdit();
    searchEdit->setPlaceholderText("Search faculty, course, room...");
    searchEdit->setClearButtonEnabled(true);
    searchEdit->setMinimumWidth(190);
    searchEdit->setMaximumWidth(240);

    auto *sampleBtn = new QPushButton("Load Sample Data");
    sampleBtn->setProperty("class", "SecondaryBtn");
    sampleBtn->setCursor(Qt::PointingHandCursor);
    if (user.role != "Admin") sampleBtn->hide();

    auto *importBtn = new QPushButton("Import CSV");
    importBtn->setProperty("class", "SecondaryBtn");
    importBtn->setCursor(Qt::PointingHandCursor);
    if (user.role == "Faculty") importBtn->hide();

    auto *exportBtn = new QPushButton("Export Report");
    exportBtn->setProperty("class", "SecondaryBtn");
    exportBtn->setCursor(Qt::PointingHandCursor);
    auto *exportMenu = new QMenu(exportBtn);
    exportMenu->addAction("Workload Summary (CSV)", this, &MainWindow::onExportWorkloadCsv);
    exportMenu->addAction("Course Assignments (CSV)", this, &MainWindow::onExportAssignmentsCsv);
    if (user.role == "Admin") {
        exportMenu->addAction("Audit Logs (CSV)", this, &MainWindow::onExportAuditCsv);
    }
    exportMenu->addSeparator();
    exportMenu->addAction("Workload Summary Report (PDF)", this, &MainWindow::onExportWorkloadPdf);
    exportMenu->addAction("Current Timetable (PDF)", this, &MainWindow::onExportTimetablePdf);
    exportBtn->setMenu(exportMenu);

    auto *semLbl = new QLabel("Semester:");
    semLbl->setProperty("class", "MutedLabel");
    auto *deptLbl = new QLabel("Dept:");
    deptLbl->setProperty("class", "MutedLabel");

    topLayout->addWidget(hamburgerBtn);
    topLayout->addWidget(brandLabel);
    topLayout->addSpacing(12);
    topLayout->addWidget(semLbl);
    topLayout->addWidget(semesterFilterCombo);
    topLayout->addWidget(deptLbl);
    topLayout->addWidget(deptFilterCombo);
    topLayout->addWidget(searchEdit);
    topLayout->addStretch();
    topLayout->addWidget(sampleBtn);
    topLayout->addWidget(importBtn);
    topLayout->addWidget(exportBtn);

    outerLayout->addWidget(topBar);

    // ========================================================================
    // BODY: COLLAPSIBLE LEFT SIDEBAR + WORKSPACE STACK
    // ========================================================================
    auto *bodyRow = new QHBoxLayout();
    bodyRow->setSpacing(0);
    bodyRow->setContentsMargins(0, 0, 0, 0);

    sidebarFrame = new QFrame();
    sidebarFrame->setObjectName("Sidebar");
    sidebarFrame->setMinimumWidth(205);
    sidebarFrame->setMaximumWidth(205);
    auto *sideLayout = new QVBoxLayout(sidebarFrame);
    sideLayout->setContentsMargins(8, 12, 8, 10);
    sideLayout->setSpacing(3);

    navButtonGroup = new QButtonGroup(container);
    navButtonGroup->setExclusive(true);

    auto addNavButton = [&](const QString &text, int index) -> QPushButton* {
        auto *btn = new QPushButton(text);
        btn->setProperty("class", "NavBtn");
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        navButtonGroup->addButton(btn, index);
        sideLayout->addWidget(btn);
        return btn;
    };

    auto *btnDash = addNavButton("Dashboard & Workload", 0);
    addNavButton("Course Scheduler", 1);
    addNavButton("Weekly Timetable", 2);
    addNavButton("Leave & Load Requests", 3);
    auto *btnCatalog = addNavButton("Academic Catalogs", 4);
    auto *btnUsers = addNavButton("User Management", 5);
    auto *btnAudit = addNavButton("System Audit Logs", 6);

    if (user.role == "Faculty") {
        btnCatalog->hide();
    }
    if (user.role != "Admin") {
        btnUsers->hide();
        btnAudit->hide();
    }

    btnDash->setChecked(true);
    sideLayout->addStretch();

    auto *userCard = new QFrame();
    userCard->setStyleSheet(
        "background-color: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 4px; padding: 8px;"
    );
    auto *userCardLayout = new QVBoxLayout(userCard);
    userCardLayout->setContentsMargins(4, 4, 4, 4);
    userCardLayout->setSpacing(5);

    const QString displayName = user.linkedFacultyName.isEmpty() ? user.username : user.linkedFacultyName;
    auto *userNameLbl = new QLabel(displayName);
    userNameLbl->setStyleSheet("color: #1E293B; font-weight: 600; font-size: 12px; border: none;");
    userNameLbl->setWordWrap(true);

    QString roleBadgeText = user.role;
    if (user.role == "HOD") roleBadgeText += " • " + user.department;
    auto *userSubLbl = new QLabel("@" + user.username + " (" + roleBadgeText + ")");
    userSubLbl->setStyleSheet("color: #475569; font-size: 11px; border: none;");
    userSubLbl->setWordWrap(true);

    auto *changePwdBtn = new QPushButton("Change Password");
    changePwdBtn->setProperty("class", "SecondaryBtn");
    changePwdBtn->setCursor(Qt::PointingHandCursor);

    auto *logoutBtn = new QPushButton("Logout / Switch Role");
    logoutBtn->setProperty("class", "DangerBtn");
    logoutBtn->setCursor(Qt::PointingHandCursor);

    userCardLayout->addWidget(userNameLbl);
    userCardLayout->addWidget(userSubLbl);
    userCardLayout->addWidget(changePwdBtn);
    userCardLayout->addWidget(logoutBtn);
    sideLayout->addWidget(userCard);

    auto *contentWrapper = new QWidget();
    auto *contentLayout = new QVBoxLayout(contentWrapper);
    contentLayout->setContentsMargins(12, 10, 12, 10);
    contentLayout->setSpacing(8);

    pageStack = new QStackedWidget();
    contentLayout->addWidget(pageStack, 1);

    dashboardPage = new DashboardPage(user);
    schedulerPage = new SchedulerPage(user);
    timetablePage = new TimetablePage(user);
    requestsPage = new RequestsPage(user);
    catalogPage = new CatalogPage(user);
    adminUsersPage = new AdminUsersPage(user);
    auditPage = new AuditPage();

    pageStack->addWidget(dashboardPage);
    pageStack->addWidget(schedulerPage);
    pageStack->addWidget(timetablePage);
    pageStack->addWidget(requestsPage);
    pageStack->addWidget(catalogPage);
    pageStack->addWidget(adminUsersPage);
    pageStack->addWidget(auditPage);

    bodyRow->addWidget(sidebarFrame);
    bodyRow->addWidget(contentWrapper, 1);
    outerLayout->addLayout(bodyRow, 1);

    connect(hamburgerBtn, &QPushButton::clicked, this, &MainWindow::onToggleSidebar);
    connect(navButtonGroup, QOverload<int>::of(&QButtonGroup::idClicked),
            this, &MainWindow::onNavigationChanged);
    connect(changePwdBtn, &QPushButton::clicked, this, [this]() {
        ChangePasswordDialog dlg(m_user.id, m_user.username, this);
        dlg.exec();
    });
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogout);
    connect(semesterFilterCombo, &QComboBox::currentTextChanged, this, &MainWindow::refreshAll);
    connect(deptFilterCombo, &QComboBox::currentTextChanged, this, &MainWindow::refreshAll);
    connect(searchEdit, &QLineEdit::textChanged, this, &MainWindow::refreshAll);
    connect(sampleBtn, &QPushButton::clicked, this, &MainWindow::onLoadSampleData);
    connect(importBtn, &QPushButton::clicked, this, &MainWindow::onImportCsv);

    connect(dashboardPage, &DashboardPage::dataChanged, this, &MainWindow::refreshAll);
    connect(schedulerPage, &SchedulerPage::dataChanged, this, &MainWindow::refreshAll);
    connect(requestsPage, &RequestsPage::dataChanged, this, &MainWindow::refreshAll);
    connect(catalogPage, &CatalogPage::dataChanged, this, &MainWindow::refreshAll);
    connect(adminUsersPage, &AdminUsersPage::dataChanged, this, &MainWindow::refreshAll);

    return container;
}

void MainWindow::onToggleSidebar() {
    if (!sidebarFrame) return;
    m_sidebarCollapsed = !m_sidebarCollapsed;
    const int startW = sidebarFrame->width();
    const int endW = m_sidebarCollapsed ? 0 : 205;

    auto *animMin = new QPropertyAnimation(sidebarFrame, "minimumWidth", this);
    animMin->setDuration(160);
    animMin->setStartValue(startW);
    animMin->setEndValue(endW);
    animMin->start(QAbstractAnimation::DeleteWhenStopped);

    auto *animMax = new QPropertyAnimation(sidebarFrame, "maximumWidth", this);
    animMax->setDuration(160);
    animMax->setStartValue(startW);
    animMax->setEndValue(endW);
    animMax->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::onLoadSampleData() {
    DatabaseManager::loadSampleData();
    refreshAll();
    QMessageBox::information(this, "Sample Data", "Sample academic dataset is verified/loaded.");
}

void MainWindow::applyRbacPolicies() {
    if (m_user.role == "HOD") {
        deptFilterCombo->clear();
        deptFilterCombo->addItem(m_user.department);
        deptFilterCombo->setEnabled(false);
    } else if (m_user.role == "Faculty") {
        deptFilterCombo->setEnabled(false);
    }
}

void MainWindow::onNavigationChanged(int pageIndex) {
    if (pageStack) {
        pageStack->setCurrentIndex(pageIndex);
    }
}

void MainWindow::onLogout() {
    AuditRepository::logAudit(m_user.username, m_user.role, "LOGOUT", "User signed out of session.");
    m_user = UserAccount{};

    loginView->resetForm();
    rootStack->setCurrentWidget(loginView);

    if (workspaceWidget) {
        rootStack->removeWidget(workspaceWidget);
        workspaceWidget->deleteLater();
        workspaceWidget = nullptr;
    }
    sidebarFrame = nullptr;
    dashboardPage = nullptr;
    schedulerPage = nullptr;
    timetablePage = nullptr;
    requestsPage = nullptr;
    catalogPage = nullptr;
    adminUsersPage = nullptr;
    auditPage = nullptr;
}

void MainWindow::populateDepartmentFilter() {
    if (!semesterFilterCombo || !deptFilterCombo) return;
    const QString curSem = semesterFilterCombo->currentText();
    semesterFilterCombo->blockSignals(true);
    semesterFilterCombo->clear();
    semesterFilterCombo->addItem("All Semesters");
    for (const auto &s : CatalogRepository::getSemesters()) {
        semesterFilterCombo->addItem(s.name);
    }
    const int sIdx = semesterFilterCombo->findText(curSem);
    semesterFilterCombo->setCurrentIndex(sIdx >= 0 ? sIdx : 0);
    semesterFilterCombo->blockSignals(false);

    if (m_user.role == "HOD") return;
    const QString current = deptFilterCombo->currentText();
    deptFilterCombo->blockSignals(true);
    deptFilterCombo->clear();
    deptFilterCombo->addItem("All Departments");
    QStringList depts;
    for (const auto &d : CatalogRepository::getDepartments()) depts << d.name;
    for (const auto &d : FacultyRepository::getDistinctDepartments()) {
        if (!depts.contains(d)) depts << d;
    }
    depts.sort();
    deptFilterCombo->addItems(depts);
    const int idx = deptFilterCombo->findText(current);
    deptFilterCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    deptFilterCombo->blockSignals(false);
}

void MainWindow::refreshAll() {
    if (!workspaceWidget) return;
    populateDepartmentFilter();

    const QString sem = semesterFilterCombo->currentText();
    const QString dept = deptFilterCombo->currentText();
    const QString search = searchEdit->text();

    const QString scopeDept = (m_user.role == "HOD") ? m_user.department : "All Departments";
    const int scopeFid = (m_user.role == "Faculty") ? m_user.facultyId : -1;
    const auto scopedFaculty = FacultyRepository::getFacultyList(scopeDept, scopeFid);

    dashboardPage->refresh(sem, dept, search);
    schedulerPage->refresh(sem, dept, search, scopedFaculty);
    timetablePage->refresh(sem, scopedFaculty);
    const int pendingReqs = requestsPage->refresh(dept, scopedFaculty);
    dashboardPage->setPendingRequestsCount(pendingReqs);

    if (m_user.role != "Faculty") {
        catalogPage->refresh();
    }
    if (m_user.role == "Admin") {
        adminUsersPage->refresh(FacultyRepository::getFacultyList());
        auditPage->refresh();
    }
}

void MainWindow::onExportWorkloadCsv() {
    const QString fileName = QFileDialog::getSaveFileName(
        this, "Export Workload Report", "faculty_workload_report.csv", "CSV Files (*.csv)"
    );
    if (fileName.isEmpty()) return;

    const QString deptFilter = (m_user.role == "HOD") ? m_user.department : deptFilterCombo->currentText();
    const int specificFid = (m_user.role == "Faculty") ? m_user.facultyId : -1;
    const auto summaries = WorkloadService::getWorkloadSummaries(
        semesterFilterCombo->currentText(), deptFilter, searchEdit->text(), specificFid
    );

    QString err;
    if (ExportImportService::exportWorkloadSummaryCsv(fileName, summaries, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "EXPORT_CSV", "Exported workload summary report.");
        QMessageBox::information(this, "Export Complete", "Workload summary exported successfully.");
    } else {
        QMessageBox::critical(this, "Export Failed", err);
    }
}

void MainWindow::onExportAssignmentsCsv() {
    const QString fileName = QFileDialog::getSaveFileName(
        this, "Export Course Assignments", "assignments_report.csv", "CSV Files (*.csv)"
    );
    if (fileName.isEmpty()) return;

    const QString deptFilter = (m_user.role == "HOD") ? m_user.department : deptFilterCombo->currentText();
    const int specificFid = (m_user.role == "Faculty") ? m_user.facultyId : -1;
    const auto list = AssignmentRepository::getAssignments(
        semesterFilterCombo->currentText(), deptFilter, searchEdit->text(), specificFid
    );

    QString err;
    if (ExportImportService::exportAssignmentsCsv(fileName, list, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "EXPORT_CSV", "Exported course assignments.");
        QMessageBox::information(this, "Export Complete", "Assignments exported successfully.");
    } else {
        QMessageBox::critical(this, "Export Failed", err);
    }
}

void MainWindow::onExportAuditCsv() {
    const QString fileName = QFileDialog::getSaveFileName(
        this, "Export Audit Logs", "audit_logs.csv", "CSV Files (*.csv)"
    );
    if (fileName.isEmpty()) return;

    QString err;
    if (ExportImportService::exportAuditLogsCsv(fileName, AuditRepository::getAuditLogs(1000), err)) {
        QMessageBox::information(this, "Export Complete", "Audit logs exported successfully.");
    } else {
        QMessageBox::critical(this, "Export Failed", err);
    }
}

void MainWindow::onExportWorkloadPdf() {
    const QString fileName = QFileDialog::getSaveFileName(
        this, "Export Workload Summary PDF", "faculty_workload_report.pdf", "PDF Files (*.pdf)"
    );
    if (fileName.isEmpty()) return;

    const QString deptFilter = (m_user.role == "HOD") ? m_user.department : deptFilterCombo->currentText();
    const int specificFid = (m_user.role == "Faculty") ? m_user.facultyId : -1;
    const auto summaries = WorkloadService::getWorkloadSummaries(
        semesterFilterCombo->currentText(), deptFilter, searchEdit->text(), specificFid
    );

    QString err;
    const QString title = QString("Faculty Workload Summary — %1 (%2)")
        .arg(semesterFilterCombo->currentText(), deptFilter);
    if (PdfReportService::exportWorkloadSummaryPdf(fileName, title, summaries, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "EXPORT_PDF", "Exported workload summary PDF.");
        QMessageBox::information(this, "PDF Exported", "Workload summary PDF saved successfully.");
    } else {
        QMessageBox::critical(this, "PDF Export Failed", err);
    }
}

void MainWindow::onExportTimetablePdf() {
    const QString fileName = QFileDialog::getSaveFileName(
        this, "Export Timetable PDF", "weekly_timetable.pdf", "PDF Files (*.pdf)"
    );
    if (fileName.isEmpty()) return;

    const QString sem = semesterFilterCombo->currentText();
    QList<Assignment> schedule;
    QString title;

    if (timetablePage->currentMode().startsWith("Room")) {
        const QString room = timetablePage->currentRoomName();
        schedule = AssignmentRepository::getRoomSchedule(room, sem);
        title = QString("Room Schedule: %1 (%2)").arg(room, sem);
    } else {
        const int fid = timetablePage->currentFacultyId();
        schedule = AssignmentRepository::getFacultySchedule(fid, sem);
        title = QString("Faculty Weekly Timetable (%1)").arg(sem);
    }

    QString err;
    if (PdfReportService::exportTimetablePdf(fileName, title, schedule, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "EXPORT_PDF", "Exported timetable PDF.");
        QMessageBox::information(this, "PDF Exported", "Timetable PDF saved successfully.");
    } else {
        QMessageBox::critical(this, "PDF Export Failed", err);
    }
}

void MainWindow::onImportCsv() {
    QDialog dlg(this);
    dlg.setWindowTitle("Bulk CSV Import");
    dlg.resize(720, 440);
    auto *layout = new QVBoxLayout(&dlg);

    auto *topRow = new QHBoxLayout();
    auto *typeCombo = new QComboBox();
    typeCombo->addItems({"Faculty (Name,Department,Designation,MaxHours)",
                         "Courses (Code,Name,Department,ActivityType,Hours,Enrollment,RoomType)",
                         "Rooms (Name,Building,Capacity,RoomType,Equipment)"});
    auto *browseBtn = new QPushButton("Choose CSV File...");
    browseBtn->setProperty("class", "PrimaryBtn");
    topRow->addWidget(typeCombo, 1);
    topRow->addWidget(browseBtn);
    layout->addLayout(topRow);

    auto *previewTable = new QTableWidget(0, 3);
    previewTable->setHorizontalHeaderLabels({"Line", "Valid", "Details / Error"});
    previewTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    previewTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(previewTable);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    btns->button(QDialogButtonBox::Ok)->setText("Commit Valid Rows");
    btns->button(QDialogButtonBox::Ok)->setEnabled(false);
    layout->addWidget(btns);

    QList<CsvImportPreviewRow> cachedRows;

    connect(browseBtn, &QPushButton::clicked, &dlg, [&]() {
        const QString path = QFileDialog::getOpenFileName(&dlg, "Select CSV File", QString(), "CSV Files (*.csv)");
        if (path.isEmpty()) return;

        QString err;
        const int mode = typeCombo->currentIndex();
        if (mode == 0) cachedRows = ExportImportService::previewFacultyCsv(path, err);
        else if (mode == 1) cachedRows = ExportImportService::previewCoursesCsv(path, err);
        else cachedRows = ExportImportService::previewRoomsCsv(path, err);

        if (!err.isEmpty()) {
            QMessageBox::warning(&dlg, "CSV Error", err);
            return;
        }

        previewTable->setRowCount(cachedRows.size());
        int validCount = 0;
        for (int i = 0; i < cachedRows.size(); ++i) {
            const auto &r = cachedRows[i];
            if (r.valid) validCount++;
            previewTable->setItem(i, 0, new QTableWidgetItem(QString::number(r.lineNumber)));
            previewTable->setItem(i, 1, new QTableWidgetItem(r.valid ? "Yes" : "No"));
            previewTable->setItem(i, 2, new QTableWidgetItem(r.valid ? r.fields.join(" | ") : r.error));
        }
        btns->button(QDialogButtonBox::Ok)->setEnabled(validCount > 0);
    });

    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted && !cachedRows.isEmpty()) {
        QString err;
        int inserted = 0;
        const int mode = typeCombo->currentIndex();
        if (mode == 0) inserted = ExportImportService::commitFacultyImport(cachedRows, err);
        else if (mode == 1) inserted = ExportImportService::commitCoursesImport(cachedRows, err);
        else inserted = ExportImportService::commitRoomsImport(cachedRows, err);

        AuditRepository::logAudit(m_user.username, m_user.role, "IMPORT_CSV",
                                  QString("Imported %1 rows (%2)").arg(inserted).arg(typeCombo->currentText()));
        refreshAll();
        QMessageBox::information(this, "Import Complete", QString("Successfully imported %1 valid records.").arg(inserted));
    }
}
