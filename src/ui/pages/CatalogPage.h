#ifndef CATALOGPAGE_H
#define CATALOGPAGE_H

#include "models/Models.h"
#include <QWidget>

class QTableWidget;
class QLineEdit;
class QComboBox;
class QDoubleSpinBox;
class QSpinBox;

class CatalogPage : public QWidget {
    Q_OBJECT
public:
    explicit CatalogPage(const UserAccount &user, QWidget *parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private:
    QWidget* createSemestersTab();
    QWidget* createDepartmentsTab();
    QWidget* createActivityTypesTab();
    QWidget* createRoomsTab();
    QWidget* createCoursesTab();

    UserAccount m_user;

    QTableWidget *semTable;
    QTableWidget *deptTable;
    QTableWidget *actTable;
    QTableWidget *roomTable;
    QTableWidget *courseTable;

    QComboBox *courseDeptCombo;
    QComboBox *courseActCombo;
};

#endif // CATALOGPAGE_H
