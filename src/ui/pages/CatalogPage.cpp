#include "CatalogPage.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

CatalogPage::CatalogPage(const UserAccount &user, QWidget *parent)
    : QWidget(parent), m_user(user) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *tabs = new QTabWidget();
    tabs->setDocumentMode(true);
    tabs->tabBar()->setDrawBase(false);
    tabs->tabBar()->setExpanding(false);
    tabs->addTab(createSemestersTab(), "Semesters");
    tabs->addTab(createCoursesTab(), "Courses");
    tabs->addTab(createRoomsTab(), "Rooms & Labs");
    tabs->addTab(createActivityTypesTab(), "Activity Weights");
    tabs->addTab(createDepartmentsTab(), "Departments");

    layout->addWidget(tabs);
}

QWidget* CatalogPage::createSemestersTab() {
    auto *w = new QWidget();
    auto *hl = new QHBoxLayout(w);

    auto *box = new QGroupBox("Add Semester");
    box->setFixedWidth(300);
    auto *form = new QFormLayout(box);
    auto *nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("e.g., Fall 2027");
    auto *startEdit = new QLineEdit();
    startEdit->setPlaceholderText("YYYY-MM-DD");
    auto *endEdit = new QLineEdit();
    endEdit->setPlaceholderText("YYYY-MM-DD");
    auto *addBtn = new QPushButton("Add Semester");
    addBtn->setProperty("class", "PrimaryBtn");
    form->addRow("Name:", nameEdit);
    form->addRow("Start Date:", startEdit);
    form->addRow("End Date:", endEdit);
    form->addRow(addBtn);

    auto *right = new QVBoxLayout();
    semTable = new QTableWidget(0, 4);
    semTable->setHorizontalHeaderLabels({"SEMESTER", "START DATE", "END DATE", "STATUS"});
    semTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    semTable->verticalHeader()->setVisible(false);
    semTable->setShowGrid(false);
    semTable->setAlternatingRowColors(true);
    semTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    semTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *btnRow = new QHBoxLayout();
    auto *toggleBtn = new QPushButton("Toggle Active");
    toggleBtn->setProperty("class", "SecondaryBtn");
    auto *delBtn = new QPushButton("Delete Selected");
    delBtn->setProperty("class", "DangerBtn");
    btnRow->addWidget(toggleBtn);
    btnRow->addWidget(delBtn);
    btnRow->addStretch();
    right->addWidget(semTable);
    right->addLayout(btnRow);

    hl->addWidget(box);
    hl->addLayout(right, 1);

    connect(addBtn, &QPushButton::clicked, this, [=]() {
        QString err;
        if (CatalogRepository::addSemester(nameEdit->text(), startEdit->text(), endEdit->text(), true, err)) {
            AuditRepository::logAudit(m_user.username, m_user.role, "CATALOG_ADD_SEM", nameEdit->text().trimmed());
            nameEdit->clear();
            startEdit->clear();
            endEdit->clear();
            emit dataChanged();
        } else {
            QMessageBox::warning(this, "Error", err);
        }
    });
    connect(toggleBtn, &QPushButton::clicked, this, [=]() {
        int r = semTable->currentRow();
        if (r < 0) return;
        int id = semTable->item(r, 0)->data(Qt::UserRole).toInt();
        bool active = semTable->item(r, 3)->text() == "Active";
        CatalogRepository::setSemesterActive(id, !active);
        emit dataChanged();
    });
    connect(delBtn, &QPushButton::clicked, this, [=]() {
        int r = semTable->currentRow();
        if (r < 0) return;
        CatalogRepository::deleteSemester(semTable->item(r, 0)->data(Qt::UserRole).toInt());
        emit dataChanged();
    });
    return w;
}

QWidget* CatalogPage::createDepartmentsTab() {
    auto *w = new QWidget();
    auto *hl = new QHBoxLayout(w);

    auto *box = new QGroupBox("Add Department");
    box->setFixedWidth(300);
    auto *form = new QFormLayout(box);
    auto *nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("e.g., Civil Engineering");
    auto *codeEdit = new QLineEdit();
    codeEdit->setPlaceholderText("e.g., CE");
    auto *addBtn = new QPushButton("Add Department");
    addBtn->setProperty("class", "PrimaryBtn");
    form->addRow("Name:", nameEdit);
    form->addRow("Code:", codeEdit);
    form->addRow(addBtn);

    auto *right = new QVBoxLayout();
    deptTable = new QTableWidget(0, 2);
    deptTable->setHorizontalHeaderLabels({"DEPARTMENT NAME", "CODE"});
    deptTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    deptTable->verticalHeader()->setVisible(false);
    deptTable->setShowGrid(false);
    deptTable->setAlternatingRowColors(true);
    deptTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    deptTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *delBtn = new QPushButton("Delete Selected");
    delBtn->setProperty("class", "DangerBtn");
    auto *btnRow = new QHBoxLayout();
    btnRow->addWidget(delBtn);
    btnRow->addStretch();
    right->addWidget(deptTable);
    right->addLayout(btnRow);

    hl->addWidget(box);
    hl->addLayout(right, 1);

    connect(addBtn, &QPushButton::clicked, this, [=]() {
        QString err;
        if (CatalogRepository::addDepartment(nameEdit->text(), codeEdit->text(), err)) {
            nameEdit->clear();
            codeEdit->clear();
            emit dataChanged();
        } else {
            QMessageBox::warning(this, "Error", err);
        }
    });
    connect(delBtn, &QPushButton::clicked, this, [=]() {
        int r = deptTable->currentRow();
        if (r < 0) return;
        CatalogRepository::deleteDepartment(deptTable->item(r, 0)->data(Qt::UserRole).toInt());
        emit dataChanged();
    });
    return w;
}

QWidget* CatalogPage::createActivityTypesTab() {
    auto *w = new QWidget();
    auto *hl = new QHBoxLayout(w);

    auto *box = new QGroupBox("Add Activity Weight");
    box->setFixedWidth(300);
    auto *form = new QFormLayout(box);
    auto *nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("e.g., Tutorial");
    auto *weightSpin = new QDoubleSpinBox();
    weightSpin->setRange(0.1, 3.0);
    weightSpin->setSingleStep(0.05);
    weightSpin->setValue(1.0);
    auto *colorEdit = new QLineEdit("#E0E7FF");
    auto *addBtn = new QPushButton("Add Activity Type");
    addBtn->setProperty("class", "PrimaryBtn");
    form->addRow("Name:", nameEdit);
    form->addRow("Weight Factor:", weightSpin);
    form->addRow("Color Hex:", colorEdit);
    form->addRow(addBtn);

    auto *right = new QVBoxLayout();
    actTable = new QTableWidget(0, 3);
    actTable->setHorizontalHeaderLabels({"ACTIVITY TYPE", "WEIGHT FACTOR", "COLOR HEX"});
    actTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    actTable->verticalHeader()->setVisible(false);
    actTable->setShowGrid(false);
    actTable->setAlternatingRowColors(true);
    actTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    actTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *delBtn = new QPushButton("Delete Selected");
    delBtn->setProperty("class", "DangerBtn");
    auto *btnRow = new QHBoxLayout();
    btnRow->addWidget(delBtn);
    btnRow->addStretch();
    right->addWidget(actTable);
    right->addLayout(btnRow);

    hl->addWidget(box);
    hl->addLayout(right, 1);

    connect(addBtn, &QPushButton::clicked, this, [=]() {
        QString err;
        if (CatalogRepository::addActivityType(nameEdit->text(), weightSpin->value(), colorEdit->text(), err)) {
            nameEdit->clear();
            emit dataChanged();
        } else {
            QMessageBox::warning(this, "Error", err);
        }
    });
    connect(delBtn, &QPushButton::clicked, this, [=]() {
        int r = actTable->currentRow();
        if (r < 0) return;
        CatalogRepository::deleteActivityType(actTable->item(r, 0)->data(Qt::UserRole).toInt());
        emit dataChanged();
    });
    return w;
}

QWidget* CatalogPage::createRoomsTab() {
    auto *w = new QWidget();
    auto *hl = new QHBoxLayout(w);

    auto *box = new QGroupBox("Add Room / Lab");
    box->setFixedWidth(310);
    auto *form = new QFormLayout(box);
    auto *nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("e.g., LH-401");
    auto *bldgEdit = new QLineEdit();
    bldgEdit->setPlaceholderText("e.g., CS Block");
    auto *capSpin = new QSpinBox();
    capSpin->setRange(5, 500);
    capSpin->setValue(60);
    auto *typeCombo = new QComboBox();
    typeCombo->addItems({"Lecture Hall", "Computer Lab", "Hardware Lab", "Project Lab", "Seminar Room", "Auditorium"});
    typeCombo->setEditable(true);
    auto *equipEdit = new QLineEdit();
    equipEdit->setPlaceholderText("e.g., Projector, Smart Board");
    auto *addBtn = new QPushButton("Add Room");
    addBtn->setProperty("class", "PrimaryBtn");

    form->addRow("Room Name:", nameEdit);
    form->addRow("Building:", bldgEdit);
    form->addRow("Capacity:", capSpin);
    form->addRow("Room Type:", typeCombo);
    form->addRow("Equipment:", equipEdit);
    form->addRow(addBtn);

    auto *right = new QVBoxLayout();
    roomTable = new QTableWidget(0, 5);
    roomTable->setHorizontalHeaderLabels({"ROOM", "BUILDING", "CAPACITY", "TYPE", "EQUIPMENT"});
    roomTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    roomTable->verticalHeader()->setVisible(false);
    roomTable->setShowGrid(false);
    roomTable->setAlternatingRowColors(true);
    roomTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    roomTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *delBtn = new QPushButton("Delete Selected");
    delBtn->setProperty("class", "DangerBtn");
    auto *btnRow = new QHBoxLayout();
    btnRow->addWidget(delBtn);
    btnRow->addStretch();
    right->addWidget(roomTable);
    right->addLayout(btnRow);

    hl->addWidget(box);
    hl->addLayout(right, 1);

    connect(addBtn, &QPushButton::clicked, this, [=]() {
        QString err;
        if (CatalogRepository::addRoom(nameEdit->text(), bldgEdit->text(), capSpin->value(),
                                       typeCombo->currentText(), equipEdit->text(), err)) {
            nameEdit->clear();
            bldgEdit->clear();
            equipEdit->clear();
            emit dataChanged();
        } else {
            QMessageBox::warning(this, "Error", err);
        }
    });
    connect(delBtn, &QPushButton::clicked, this, [=]() {
        int r = roomTable->currentRow();
        if (r < 0) return;
        CatalogRepository::deleteRoom(roomTable->item(r, 0)->data(Qt::UserRole).toInt());
        emit dataChanged();
    });
    return w;
}

QWidget* CatalogPage::createCoursesTab() {
    auto *w = new QWidget();
    auto *hl = new QHBoxLayout(w);

    auto *box = new QGroupBox("Add Course Catalog Entry");
    box->setFixedWidth(320);
    auto *form = new QFormLayout(box);
    auto *codeEdit = new QLineEdit();
    codeEdit->setPlaceholderText("e.g., CS410");
    auto *nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("e.g., Deep Learning");
    courseDeptCombo = new QComboBox();
    courseActCombo = new QComboBox();
    auto *hrsSpin = new QDoubleSpinBox();
    hrsSpin->setRange(0.5, 12.0);
    hrsSpin->setSingleStep(0.5);
    hrsSpin->setValue(3.0);
    auto *enrollSpin = new QSpinBox();
    enrollSpin->setRange(5, 500);
    enrollSpin->setValue(50);
    auto *reqRoomCombo = new QComboBox();
    reqRoomCombo->addItems({"Lecture Hall", "Computer Lab", "Hardware Lab", "Project Lab", "Seminar Room", "Auditorium"});
    reqRoomCombo->setEditable(true);
    auto *addBtn = new QPushButton("Add Course");
    addBtn->setProperty("class", "PrimaryBtn");

    form->addRow("Code:", codeEdit);
    form->addRow("Title:", nameEdit);
    form->addRow("Department:", courseDeptCombo);
    form->addRow("Default Activity:", courseActCombo);
    form->addRow("Default Hrs:", hrsSpin);
    form->addRow("Exp. Enrollment:", enrollSpin);
    form->addRow("Required Room:", reqRoomCombo);
    form->addRow(addBtn);

    auto *right = new QVBoxLayout();
    courseTable = new QTableWidget(0, 6);
    courseTable->setHorizontalHeaderLabels({"CODE", "TITLE", "DEPARTMENT", "DEFAULT DUTY", "ENROLL", "ROOM TYPE"});
    courseTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    courseTable->verticalHeader()->setVisible(false);
    courseTable->setShowGrid(false);
    courseTable->setAlternatingRowColors(true);
    courseTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    courseTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *delBtn = new QPushButton("Delete Selected");
    delBtn->setProperty("class", "DangerBtn");
    auto *btnRow = new QHBoxLayout();
    btnRow->addWidget(delBtn);
    btnRow->addStretch();
    right->addWidget(courseTable);
    right->addLayout(btnRow);

    hl->addWidget(box);
    hl->addLayout(right, 1);

    connect(addBtn, &QPushButton::clicked, this, [=]() {
        QString err;
        const QString dept = (m_user.role == "HOD") ? m_user.department : courseDeptCombo->currentText();
        if (CatalogRepository::addCourse(codeEdit->text(), nameEdit->text(), dept,
                                         courseActCombo->currentText(), hrsSpin->value(),
                                         enrollSpin->value(), reqRoomCombo->currentText(), err)) {
            codeEdit->clear();
            nameEdit->clear();
            emit dataChanged();
        } else {
            QMessageBox::warning(this, "Error", err);
        }
    });
    connect(delBtn, &QPushButton::clicked, this, [=]() {
        int r = courseTable->currentRow();
        if (r < 0) return;
        CatalogRepository::deleteCourse(courseTable->item(r, 0)->data(Qt::UserRole).toInt());
        emit dataChanged();
    });
    return w;
}

void CatalogPage::refresh() {
    const auto sems = CatalogRepository::getSemesters();
    semTable->setRowCount(sems.size());
    for (int i = 0; i < sems.size(); ++i) {
        auto *it = new QTableWidgetItem(sems[i].name);
        it->setData(Qt::UserRole, sems[i].id);
        semTable->setItem(i, 0, it);
        semTable->setItem(i, 1, new QTableWidgetItem(sems[i].startDate));
        semTable->setItem(i, 2, new QTableWidgetItem(sems[i].endDate));
        semTable->setItem(i, 3, new QTableWidgetItem(sems[i].isActive ? "Active" : "Archived"));
    }

    const auto depts = CatalogRepository::getDepartments();
    deptTable->setRowCount(depts.size());
    courseDeptCombo->clear();
    for (int i = 0; i < depts.size(); ++i) {
        auto *it = new QTableWidgetItem(depts[i].name);
        it->setData(Qt::UserRole, depts[i].id);
        deptTable->setItem(i, 0, it);
        deptTable->setItem(i, 1, new QTableWidgetItem(depts[i].code));
        courseDeptCombo->addItem(depts[i].name);
    }
    if (m_user.role == "HOD") {
        courseDeptCombo->setCurrentText(m_user.department);
        courseDeptCombo->setEnabled(false);
    }

    const auto acts = CatalogRepository::getActivityTypes();
    actTable->setRowCount(acts.size());
    courseActCombo->clear();
    for (int i = 0; i < acts.size(); ++i) {
        auto *it = new QTableWidgetItem(acts[i].name);
        it->setData(Qt::UserRole, acts[i].id);
        actTable->setItem(i, 0, it);
        actTable->setItem(i, 1, new QTableWidgetItem(QString::number(acts[i].weightFactor, 'f', 2)));
        actTable->setItem(i, 2, new QTableWidgetItem(acts[i].colorHex));
        courseActCombo->addItem(acts[i].name);
    }

    const auto rooms = CatalogRepository::getRooms();
    roomTable->setRowCount(rooms.size());
    for (int i = 0; i < rooms.size(); ++i) {
        auto *it = new QTableWidgetItem(rooms[i].name);
        it->setData(Qt::UserRole, rooms[i].id);
        roomTable->setItem(i, 0, it);
        roomTable->setItem(i, 1, new QTableWidgetItem(rooms[i].building));
        roomTable->setItem(i, 2, new QTableWidgetItem(QString::number(rooms[i].capacity)));
        roomTable->setItem(i, 3, new QTableWidgetItem(rooms[i].roomType));
        roomTable->setItem(i, 4, new QTableWidgetItem(rooms[i].equipment));
    }

    const QString deptScope = (m_user.role == "HOD") ? m_user.department : "All Departments";
    const auto courses = CatalogRepository::getCourses(deptScope);
    courseTable->setRowCount(courses.size());
    for (int i = 0; i < courses.size(); ++i) {
        auto *it = new QTableWidgetItem(courses[i].code);
        it->setData(Qt::UserRole, courses[i].id);
        courseTable->setItem(i, 0, it);
        courseTable->setItem(i, 1, new QTableWidgetItem(courses[i].name));
        courseTable->setItem(i, 2, new QTableWidgetItem(courses[i].department));
        courseTable->setItem(i, 3, new QTableWidgetItem(courses[i].defaultActivityType));
        courseTable->setItem(i, 4, new QTableWidgetItem(QString::number(courses[i].expectedEnrollment)));
        courseTable->setItem(i, 5, new QTableWidgetItem(courses[i].requiredRoomType));
    }
}
