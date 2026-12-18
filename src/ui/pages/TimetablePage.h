#ifndef TIMETABLEPAGE_H
#define TIMETABLEPAGE_H

#include "models/Models.h"
#include <QComboBox>
#include <QWidget>

class TimetableGridWidget;

class TimetablePage : public QWidget {
    Q_OBJECT
public:
    explicit TimetablePage(const UserAccount &user, QWidget *parent = nullptr);
    void refresh(const QString &semesterFilter, const QList<Faculty> &scopedFaculty);

    // Helpers for PDF export in MainWindow
    QString currentMode() const;
    int currentFacultyId() const;
    QString currentRoomName() const;

signals:
    void dataChanged();

private slots:
    void onModeChanged();
    void refreshGrid();
    void onAssignmentDropped(int assignmentId, const QString &targetDay, const QTime &targetStart);

private:
    UserAccount m_user;
    QString m_semesterFilter = "All Semesters";
    QComboBox *viewModeCombo;
    QComboBox *targetSelectorCombo;
    TimetableGridWidget *timetableGrid;
    QList<Faculty> m_cachedFaculty;
};

#endif // TIMETABLEPAGE_H
