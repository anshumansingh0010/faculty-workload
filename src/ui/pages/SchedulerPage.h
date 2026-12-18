#ifndef SCHEDULERPAGE_H
#define SCHEDULERPAGE_H

#include "models/Models.h"
#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QPushButton>
#include <QTableWidget>
#include <QTimeEdit>
#include <QWidget>

class SchedulerPage : public QWidget {
    Q_OBJECT
public:
    explicit SchedulerPage(const UserAccount &user, QWidget *parent = nullptr);
    void refresh(const QString &semesterFilter, const QString &deptFilter,
                 const QString &searchQuery, const QList<Faculty> &scopedFaculty);

signals:
    void dataChanged();

private slots:
    void onAssignCourse();
    void onEditAssignment();
    void onDeleteAssignment();
    void onAutoSuggest();
    void updateCalculatedHoursPreview();

private:
    UserAccount m_user;
    QGroupBox *scheduleFormGroup;
    QComboBox *assignFacultyCombo;
    QLineEdit *courseCodeEdit;
    QLineEdit *courseNameEdit;
    QComboBox *activityTypeCombo;
    QList<QCheckBox *> dayCheckboxes;
    QTimeEdit *startTimeEdit;
    QTimeEdit *endTimeEdit;
    QLineEdit *roomEdit;
    QComboBox *semesterCombo;
    QLabel *durationPreviewLabel;
    QTableWidget *assignmentsTable;
    QPushButton *editAssignBtn;
    QPushButton *deleteAssignBtn;
};

#endif // SCHEDULERPAGE_H
