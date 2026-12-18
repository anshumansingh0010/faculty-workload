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

    UserAccount m_user;
    QLabel *kpiFacultyValue;
    QLabel *kpiAvgUtilValue;
    QLabel *kpiOverloadValue;
    QLabel *kpiPendingReqValue;
    DepartmentChartWidget *deptChart;

    QGroupBox *facultyRegGroup;
    QLineEdit *facultyNameEdit;
    QComboBox *departmentCombo;
    QComboBox *designationCombo;
    QDoubleSpinBox *maxHoursSpin;
    QTableWidget *summaryTable;
    QPushButton *editFacultyBtn;
    QPushButton *deleteFacultyBtn;
};

#endif // DASHBOARDPAGE_H
