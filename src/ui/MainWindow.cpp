#include "MainWindow.h"
#include "ChangePasswordDialog.h"
#include "PdfReportService.h"
#include "ThemeManager.h"
#include "db/AssignmentRepository.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"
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

#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(const UserAccount &currentUser, QWidget *parent)
    : QMainWindow(parent), m_user(currentUser) {
    ThemeManager::applyToWidget(this);
    setupUi();
    applyRbacPolicies();
    refreshAll();
}

void MainWindow::setupUi() {
    setWindowTitle("Academic Workload & Timetable ERP v4.0");
    resize(1360, 820);

    auto *central = new QWidget(this);
    setCentralWidget(central);

    auto *rootLayout = new QHBoxLayout(central);
    rootLayout->setSpacing(0);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    auto *sidebar = new QFrame();
    sidebar->setObjectName("Sidebar");
    sidebar->setFixedWidth(235);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(14, 20, 14, 18);
    sideLayout->setSpacing(6);

    auto *brandLabel = new QLabel("ACADEMIC ERP");
    brandLabel->setStyleSheet("color: #38BDF8; font-size: 16px; font-weight: bold; letter-spacing: 1px;");

    QString roleBadgeText = m_user.role.toUpper();
    if (m_user.role == "HOD") {
        roleBadgeText += " • " + m_user.department;
    }
    auto *roleBadge = new QLabel(roleBadgeText);
    roleBadge->setStyleSheet(
        "background-color: #1E293B; color: #93C5FD; padding: 4px 8px; "
        "border-radius: 5px; font-size: 11px; font-weight: bold;"
    );

    sideLayout->addWidget(brandLabel);
    sideLayout->addWidget(roleBadge);
    sideLayout->addSpacing(16);

    navButtonGroup = new QButtonGroup(this);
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

    auto *btnDash = addNavButton("1. Dashboard & Summary", 0);
    addNavButton("2. Course Scheduler", 1);
    addNavButton("3. Weekly Timetable", 2);
    addNavButton("4. Leave & Load Requests", 3);
    auto *btnCatalog = addNavButton("5. Academic Catalogs", 4);
    auto *btnUsers = addNavButton("6. User Management", 5);
    auto *btnAudit = addNavButton("7. System Audit Logs", 6);

    if (m_user.role == "Faculty") {
        btnCatalog->hide();
    }
    if (m_user.role != "Admin") {
        btnUsers->hide();
        btnAudit->hide();
    }

    btnDash->setChecked(true);
    sideLayout->addStretch();

    auto *userCard = new QFrame();
    userCard->setStyleSheet("background-color: #1E293B; border-radius: 8px; padding: 8px;");
    auto *userCardLayout = new QVBoxLayout(userCard);
    userCardLayout->setSpacing(4);

    const QString displayName = m_user.linkedFacultyName.isEmpty() ? m_user.username : m_user.linkedFacultyName;
    auto *userNameLbl = new QLabel(displayName);
    userNameLbl->setStyleSheet("color: #F8FAFC; font-weight: bold; font-size: 12px;");
    userNameLbl->setWordWrap(true);

    auto *userSubLbl = new QLabel("User: @" + m_user.username);
    userSubLbl->setStyleSheet("color: #94A3B8; font-size: 11px;");

    auto *changePwdBtn = new QPushButton("Change Password");
    changePwdBtn->setCursor(Qt::PointingHandCursor);
    changePwdBtn->setStyleSheet(
        "QPushButton { background-color: #1E3A8A; color: #F8FAFC; border: none; "
        "border-radius: 6px; padding: 6px; font-weight: bold; font-size: 11px; margin-top: 4px; }"
        "QPushButton:hover { background-color: #2563EB; }"
    );

    auto *logoutBtn = new QPushButton("Logout / Switch Role");
    logoutBtn->setCursor(Qt::PointingHandCursor);
    logoutBtn->setStyleSheet(
        "QPushButton { background-color: #334155; color: #F8FAFC; border: none; "
        "border-radius: 6px; padding: 7px; font-weight: bold; font-size: 11px; margin-top: 2px; }"
        "QPushButton:hover { background-color: #DC2626; }"
    );

    userCardLayout->addWidget(userNameLbl);
    userCardLayout->addWidget(userSubLbl);
    userCardLayout->addWidget(changePwdBtn);
    userCardLayout->addWidget(logoutBtn);
    sideLayout->addWidget(userCard);

    auto *rightContainer = new QWidget();
    auto *rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(18, 14, 18, 14);
    rightLayout->setSpacing(12);

    auto *headerFrame = new QFrame();
    headerFrame->setProperty("class", "Card");
    auto *headerLayout = new QHBoxLayout(headerFrame);
    headerLayout->setContentsMargins(14, 10, 14, 10);

    pageTitleLabel = new QLabel("Dashboard & Workload Summary");
    pageTitleLabel->setStyleSheet("font-size: 17px; font-weight: bold;");

    semesterFilterCombo = new QComboBox();
    semesterFilterCombo->addItem("All Semesters");

    deptFilterCombo = new QComboBox();
    deptFilterCombo->addItem("All Departments");

    searchEdit = new QLineEdit();
    searchEdit->setPlaceholderText("Search faculty, course, room...");
    searchEdit->setClearButtonEnabled(true);
    searchEdit->setMaximumWidth(210);

    auto *themeBtn = new QPushButton(
        ThemeManager::currentTheme() == ThemeManager::Theme::Dark ? "Light Mode" : "Dark Mode"
    );
    themeBtn->setProperty("class", "SecondaryBtn");

    auto *importBtn = new QPushButton("Import CSV...");
    importBtn->setProperty("class", "SecondaryBtn");
    if (m_user.role == "Faculty") importBtn->hide();

    auto *exportBtn = new QPushButton("Export");
    exportBtn->setProperty("class", "SecondaryBtn");
    auto *exportMenu = new QMenu(exportBtn);
    exportMenu->addAction("Workload Summary (CSV)", this, &MainWindow::onExportWorkloadCsv);
    exportMenu->addAction("Course Assignments (CSV)", this, &MainWindow::onExportAssignmentsCsv);
    if (m_user.role == "Admin") {
        exportMenu->addAction("Audit Logs (CSV)", this, &MainWindow::onExportAuditCsv);
    }
    exportMenu->addSeparator();
    exportMenu->addAction("Workload Summary Report (PDF)", this, &MainWindow::onExportWorkloadPdf);
    exportMenu->addAction("Current Timetable (PDF)", this, &MainWindow::onExportTimetablePdf);
    exportBtn->setMenu(exportMenu);

    headerLayout->addWidget(pageTitleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(new QLabel("Semester:"));
    headerLayout->addWidget(semesterFilterCombo);
    headerLayout->addWidget(new QLabel("Dept:"));
    headerLayout->addWidget(deptFilterCombo);
    headerLayout->addWidget(searchEdit);
    headerLayout->addWidget(themeBtn);
    headerLayout->addWidget(importBtn);
    headerLayout->addWidget(exportBtn);

    rightLayout->addWidget(headerFrame);

    pageStack = new QStackedWidget();
    rightLayout->addWidget(pageStack, 1);

    dashboardPage = new DashboardPage(m_user);
    schedulerPage = new SchedulerPage(m_user);
    timetablePage = new TimetablePage(m_user);
    requestsPage = new RequestsPage(m_user);
    catalogPage = new CatalogPage(m_user);
    adminUsersPage = new AdminUsersPage(m_user);
    auditPage = new AuditPage();

    pageStack->addWidget(dashboardPage);
    pageStack->addWidget(schedulerPage);
    pageStack->addWidget(timetablePage);
    pageStack->addWidget(requestsPage);
    pageStack->addWidget(catalogPage);
    pageStack->addWidget(adminUsersPage);
    pageStack->addWidget(auditPage);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(rightContainer, 1);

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
    connect(themeBtn, &QPushButton::clicked, this, [this, themeBtn]() {
        onToggleTheme();
        themeBtn->setText(ThemeManager::currentTheme() == ThemeManager::Theme::Dark ? "Light Mode" : "Dark Mode");
    });
    connect(importBtn, &QPushButton::clicked, this, &MainWindow::onImportCsv);

    connect(dashboardPage, &DashboardPage::dataChanged, this, &MainWindow::refreshAll);
    connect(schedulerPage, &SchedulerPage::dataChanged, this, &MainWindow::refreshAll);
    connect(requestsPage, &RequestsPage::dataChanged, this, &MainWindow::refreshAll);
    connect(catalogPage, &CatalogPage::dataChanged, this, &MainWindow::refreshAll);
    connect(adminUsersPage, &AdminUsersPage::dataChanged, this, &MainWindow::refreshAll);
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
    pageStack->setCurrentIndex(pageIndex);
    const QStringList titles = {
        "Dashboard & Workload Summary",
        "Course Scheduler & Clash Detection",
        "Weekly Faculty Timetable Matrix",
        "Leave & Workload Adjustment Requests",
        "Academic Catalogs (Semesters, Courses, Rooms, Weights)",
        "RBAC User & Role Management",
        "System Security & Activity Audit Log"
    };
    if (pageIndex >= 0 && pageIndex < titles.size()) {
        pageTitleLabel->setText(titles[pageIndex]);
    }
}

void MainWindow::onLogout() {
    AuditRepository::logAudit(m_user.username, m_user.role, "LOGOUT", "User signed out of session.");
    m_logoutRequested = true;
    close();
}

void MainWindow::populateDepartmentFilter() {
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

void MainWindow::onToggleTheme() {
    const auto next = (ThemeManager::currentTheme() == ThemeManager::Theme::Dark)
        ? ThemeManager::Theme::Light
        : ThemeManager::Theme::Dark;
    ThemeManager::setTheme(next);
    ThemeManager::applyToWidget(this);
    refreshAll();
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
