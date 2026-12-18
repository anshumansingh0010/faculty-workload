#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "models/Models.h"
#include <QButtonGroup>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QStackedWidget>

class DashboardPage;
class SchedulerPage;
class TimetablePage;
class RequestsPage;
class CatalogPage;
class AdminUsersPage;
class AuditPage;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(const UserAccount &currentUser, QWidget *parent = nullptr);
    bool isLogoutRequested() const { return m_logoutRequested; }

private slots:
    void onNavigationChanged(int pageIndex);
    void onLogout();
    void onToggleTheme();
    void onExportWorkloadCsv();
    void onExportAssignmentsCsv();
    void onExportAuditCsv();
    void onExportWorkloadPdf();
    void onExportTimetablePdf();
    void onImportCsv();
    void refreshAll();

private:
    void setupUi();
    void applyRbacPolicies();
    void populateDepartmentFilter();

    UserAccount m_user;
    bool m_logoutRequested = false;

    QButtonGroup *navButtonGroup;
    QStackedWidget *pageStack;
    QLabel *pageTitleLabel;
    QComboBox *semesterFilterCombo;
    QComboBox *deptFilterCombo;
    QLineEdit *searchEdit;

    DashboardPage *dashboardPage;
    SchedulerPage *schedulerPage;
    TimetablePage *timetablePage;
    RequestsPage *requestsPage;
    CatalogPage *catalogPage;
    AdminUsersPage *adminUsersPage;
    AuditPage *auditPage;
};

#endif // MAINWINDOW_H
