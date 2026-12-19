#ifndef DASHBOARDPAGE_H
#define DASHBOARDPAGE_H

#include "models/Models.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

class DepartmentChartWidget;

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(const UserAccount &user, QWidget *parent = nullptr);
    void refresh(const QString &semesterFilter, const QString &deptFilter, const QString &searchQuery);
    void setPendingRequestsCount(int count);

signals:
    void dataChanged();

private slots:
    void onAddFaculty();
    void onEditFaculty();
    void onDeleteFaculty();

private:
    void applyRbac();
    void updateStatusLine();

    UserAccount m_user;
    int m_facultyCount = 0;
    int m_overloadedCount = 0;
    int m_pendingRequests = 0;
    double m_totalEffectiveHours = 0.0;

    QLabel *statusLineLabel = nullptr;
    DepartmentChartWidget *deptChart = nullptr;

    QGroupBox *facultyRegGroup = nullptr;
    QLineEdit *facultyNameEdit = nullptr;
    QComboBox *departmentCombo = nullptr;
    QComboBox *designationCombo = nullptr;
    QDoubleSpinBox *maxHoursSpin = nullptr;
    QTableWidget *summaryTable = nullptr;
    QPushButton *editFacultyBtn = nullptr;
    QPushButton *deleteFacultyBtn = nullptr;
};

#endif // DASHBOARDPAGE_H
