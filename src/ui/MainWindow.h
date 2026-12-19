#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "models/Models.h"
#include <QMainWindow>

class QButtonGroup;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QStackedWidget;
class LoginView;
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
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onUserAuthenticated(const UserAccount &user);
    void onToggleSidebar();
    void onLoadSampleData();
    void onNavigationChanged(int pageIndex);
    void onLogout();
    void onExportWorkloadCsv();
    void onExportAssignmentsCsv();
    void onExportAuditCsv();
    void onExportWorkloadPdf();
    void onExportTimetablePdf();
    void onImportCsv();
    void refreshAll();

private:
    QWidget* buildWorkspaceUi(const UserAccount &user);
    void applyRbacPolicies();
    void populateDepartmentFilter();

    QStackedWidget *rootStack = nullptr;
    LoginView *loginView = nullptr;
    QWidget *workspaceWidget = nullptr;

    UserAccount m_user;

    QFrame *sidebarFrame = nullptr;
    bool m_sidebarCollapsed = false;

    QButtonGroup *navButtonGroup = nullptr;
    QStackedWidget *pageStack = nullptr;
    QComboBox *semesterFilterCombo = nullptr;
    QComboBox *deptFilterCombo = nullptr;
    QLineEdit *searchEdit = nullptr;

    DashboardPage *dashboardPage = nullptr;
    SchedulerPage *schedulerPage = nullptr;
    TimetablePage *timetablePage = nullptr;
    RequestsPage *requestsPage = nullptr;
    CatalogPage *catalogPage = nullptr;
    AdminUsersPage *adminUsersPage = nullptr;
    AuditPage *auditPage = nullptr;
};

#endif // MAINWINDOW_H
