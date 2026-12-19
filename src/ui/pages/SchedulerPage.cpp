#include "SchedulerPage.h"
#include "db/AssignmentRepository.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"
#include "db/CatalogRepository.h"
#include "services/SchedulerService.h"

#include <QCompleter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QStringListModel>
#include <QVBoxLayout>

SchedulerPage::SchedulerPage(const UserAccount &user, QWidget *parent)
    : QWidget(parent), m_user(user) {
    auto *p1Layout = new QHBoxLayout(this);
    p1Layout->setContentsMargins(0, 0, 0, 0);
    p1Layout->setSpacing(12);

    scheduleFormGroup = new QGroupBox("Schedule Course / Duty");
    scheduleFormGroup->setFixedWidth(360);
    auto *schForm = new QFormLayout(scheduleFormGroup);
    schForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    schForm->setSpacing(7);

    assignFacultyCombo = new QComboBox();
    courseCodeEdit = new QLineEdit();
    courseCodeEdit->setPlaceholderText("e.g., CS405");
    courseNameEdit = new QLineEdit();
    courseNameEdit->setPlaceholderText("e.g., Compiler Design");

    activityTypeCombo = new QComboBox();
    activityTypeCombo->addItem("Lecture (1.00x weight)", 1.0);
    activityTypeCombo->addItem("Lab / Practical (0.75x weight)", 0.75);
    activityTypeCombo->addItem("Admin / Research (1.00x weight)", 1.0);

    auto *daysGrid = new QGridLayout();
    const QStringList days = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    for (int i = 0; i < days.size(); ++i) {
        auto *cb = new QCheckBox(days[i].left(3));
        cb->setProperty("fullDay", days[i]);
        if (i == 0) cb->setChecked(true);
        dayCheckboxes.append(cb);
        daysGrid->addWidget(cb, i / 3, i % 3);
    }

    startTimeEdit = new QTimeEdit(QTime(9, 0));
    startTimeEdit->setDisplayFormat("HH:mm");
    endTimeEdit = new QTimeEdit(QTime(11, 0));
    endTimeEdit->setDisplayFormat("HH:mm");

    auto *tRow = new QHBoxLayout();
    tRow->addWidget(startTimeEdit);
    tRow->addWidget(new QLabel("to"));
    tRow->addWidget(endTimeEdit);

    roomEdit = new QLineEdit();
    roomEdit->setPlaceholderText("e.g., LH-101 or AI-Lab-2");

    semesterCombo = new QComboBox();
    semesterCombo->addItems({"Fall 2026", "Spring 2027", "Summer 2027"});
    semesterCombo->setEditable(true);

    durationPreviewLabel = new QLabel();
    durationPreviewLabel->setStyleSheet("color: #16A34A; font-weight: bold;");

    auto *autoSuggestBtn = new QPushButton("Auto-Suggest Slot & Faculty...");
    autoSuggestBtn->setProperty("class", "SecondaryBtn");

    auto *assignBtn = new QPushButton("Verify & Assign Schedule");
    assignBtn->setProperty("class", "SuccessBtn");

    schForm->addRow("Faculty:", assignFacultyCombo);
    schForm->addRow("Course Code:", courseCodeEdit);
    schForm->addRow("Course Title:", courseNameEdit);
    schForm->addRow("Duty Type:", activityTypeCombo);
    schForm->addRow("Days:", daysGrid);
    schForm->addRow("Time Slot:", tRow);
    schForm->addRow("Room / Lab:", roomEdit);
    schForm->addRow("Semester:", semesterCombo);
    schForm->addRow("Load Preview:", durationPreviewLabel);
    schForm->addRow(autoSuggestBtn);
    schForm->addRow(assignBtn);

    auto *p1Right = new QVBoxLayout();
    assignmentsTable = new QTableWidget();
    assignmentsTable->setColumnCount(8);
    assignmentsTable->setHorizontalHeaderLabels({
        "Faculty", "Course", "Type", "Day & Time",
        "Room", "Raw Hrs", "Eff. Hrs", "Semester"
    });
    auto *ahdr = assignmentsTable->horizontalHeader();
    ahdr->setSectionResizeMode(0, QHeaderView::Stretch);
    ahdr->setSectionResizeMode(1, QHeaderView::Stretch);
    ahdr->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ahdr->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    ahdr->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    ahdr->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    ahdr->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    ahdr->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    assignmentsTable->verticalHeader()->setVisible(false);
    assignmentsTable->setAlternatingRowColors(true);
    assignmentsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    assignmentsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    assignmentsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *p1BtnRow = new QHBoxLayout();
    editAssignBtn = new QPushButton("Edit Selected Allocation");
    editAssignBtn->setProperty("class", "SecondaryBtn");
    deleteAssignBtn = new QPushButton("Remove Selected Allocation");
    deleteAssignBtn->setProperty("class", "DangerBtn");
    p1BtnRow->addWidget(editAssignBtn);
    p1BtnRow->addWidget(deleteAssignBtn);
    p1BtnRow->addStretch();

    p1Right->addWidget(assignmentsTable);
    p1Right->addLayout(p1BtnRow);

    p1Layout->addWidget(scheduleFormGroup);
    p1Layout->addLayout(p1Right, 1);

    if (m_user.role == "Faculty") {
        scheduleFormGroup->hide();
        editAssignBtn->hide();
        deleteAssignBtn->hide();
    }

    connect(autoSuggestBtn, &QPushButton::clicked, this, &SchedulerPage::onAutoSuggest);
    connect(assignBtn, &QPushButton::clicked, this, &SchedulerPage::onAssignCourse);
    connect(editAssignBtn, &QPushButton::clicked, this, &SchedulerPage::onEditAssignment);
    connect(deleteAssignBtn, &QPushButton::clicked, this, &SchedulerPage::onDeleteAssignment);
    connect(startTimeEdit, &QTimeEdit::timeChanged, this, &SchedulerPage::updateCalculatedHoursPreview);
    connect(endTimeEdit, &QTimeEdit::timeChanged, this, &SchedulerPage::updateCalculatedHoursPreview);
    connect(activityTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SchedulerPage::updateCalculatedHoursPreview);
    connect(courseCodeEdit, &QLineEdit::editingFinished, this, [this]() {
        const CourseInfo c = CatalogRepository::getCourseByCode(courseCodeEdit->text());
        if (c.id > 0) {
            if (courseNameEdit->text().trimmed().isEmpty()) {
                courseNameEdit->setText(c.name);
            }
            for (int i = 0; i < activityTypeCombo->count(); ++i) {
                if (activityTypeCombo->itemText(i).startsWith(c.defaultActivityType, Qt::CaseInsensitive)) {
                    activityTypeCombo->setCurrentIndex(i);
                    break;
                }
            }
        }
    });

    updateCalculatedHoursPreview();
}

void SchedulerPage::updateCalculatedHoursPreview() {
    const QTime start = startTimeEdit->time();
    const QTime end = endTimeEdit->time();
    const double weight = activityTypeCombo->currentData().toDouble();

    if (end <= start) {
        durationPreviewLabel->setStyleSheet("color: #DC2626; font-weight: bold;");
        durationPreviewLabel->setText("End time must be after Start time");
        return;
    }

    const double rawHrs = start.secsTo(end) / 3600.0;
    const double effHrs = rawHrs * weight;
    durationPreviewLabel->setStyleSheet("color: #16A34A; font-weight: bold;");
    durationPreviewLabel->setText(
        QString("%1 raw x %2 = %3 eff. hrs")
            .arg(rawHrs, 0, 'f', 2)
            .arg(weight, 0, 'f', 2)
            .arg(effHrs, 0, 'f', 2)
    );
}

void SchedulerPage::refresh(const QString &semesterFilter, const QString &deptFilter,
                            const QString &searchQuery, const QList<Faculty> &scopedFaculty) {
    const QString prevAct = activityTypeCombo->currentText();
    activityTypeCombo->blockSignals(true);
    activityTypeCombo->clear();
    for (const auto &at : CatalogRepository::getActivityTypes()) {
        activityTypeCombo->addItem(QString("%1 (%2x weight)").arg(at.name).arg(at.weightFactor, 0, 'f', 2),
                                   at.weightFactor);
    }
    const int actIdx = activityTypeCombo->findText(prevAct);
    if (actIdx >= 0) activityTypeCombo->setCurrentIndex(actIdx);
    activityTypeCombo->blockSignals(false);
    updateCalculatedHoursPreview();

    const QString prevSem = semesterCombo->currentText();
    semesterCombo->blockSignals(true);
    semesterCombo->clear();
    for (const auto &s : CatalogRepository::getSemesters(true)) {
        semesterCombo->addItem(s.name);
    }
    const int semIdx = semesterCombo->findText(prevSem);
    if (semIdx >= 0) semesterCombo->setCurrentIndex(semIdx);
    semesterCombo->blockSignals(false);

    const int prev = assignFacultyCombo->currentData().toInt();
    assignFacultyCombo->blockSignals(true);
    assignFacultyCombo->clear();
    for (const auto &f : scopedFaculty) {
        assignFacultyCombo->addItem(QString("%1 (%2)").arg(f.name, f.department), f.id);
    }
    const int idx = assignFacultyCombo->findData(prev);
    if (idx >= 0) assignFacultyCombo->setCurrentIndex(idx);
    assignFacultyCombo->blockSignals(false);

    // Refresh catalog autocomplete for course codes and rooms
    const QString scopeDept = (m_user.role == "HOD") ? m_user.department : "All Departments";
    QStringList courseCodes;
    for (const auto &c : CatalogRepository::getCourses(scopeDept)) {
        courseCodes << c.code;
    }
    auto *courseCompleter = new QCompleter(courseCodes, courseCodeEdit);
    courseCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    courseCodeEdit->setCompleter(courseCompleter);

    QStringList roomNames;
    for (const auto &r : CatalogRepository::getRooms()) {
        roomNames << r.name;
    }
    auto *roomCompleter = new QCompleter(roomNames, roomEdit);
    roomCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    roomEdit->setCompleter(roomCompleter);

    const QString effectiveDept = (m_user.role == "HOD") ? m_user.department : deptFilter;
    const int specificFid = (m_user.role == "Faculty") ? m_user.facultyId : -1;

    const auto list = AssignmentRepository::getAssignments(
        semesterFilter, effectiveDept, searchQuery, specificFid
    );

    assignmentsTable->setRowCount(list.size());
    for (int i = 0; i < list.size(); ++i) {
        const auto &a = list[i];
        auto *facItem = new QTableWidgetItem(a.facultyName);
        facItem->setData(Qt::UserRole, a.id);

        assignmentsTable->setItem(i, 0, facItem);
        assignmentsTable->setItem(i, 1, new QTableWidgetItem(QString("%1 - %2").arg(a.courseCode, a.courseName)));
        assignmentsTable->setItem(i, 2, new QTableWidgetItem(a.activityType));
        assignmentsTable->setItem(i, 3, new QTableWidgetItem(
            QString("%1 (%2-%3)").arg(a.dayOfWeek.left(3), a.startTime.toString("HH:mm"), a.endTime.toString("HH:mm"))
        ));
        assignmentsTable->setItem(i, 4, new QTableWidgetItem(a.room));
        assignmentsTable->setItem(i, 5, new QTableWidgetItem(QString::number(a.rawHours, 'f', 1)));
        assignmentsTable->setItem(i, 6, new QTableWidgetItem(QString::number(a.effectiveHours, 'f', 2)));
        assignmentsTable->setItem(i, 7, new QTableWidgetItem(a.semester));
    }
}

void SchedulerPage::onAssignCourse() {
    if (assignFacultyCombo->count() == 0) {
        QMessageBox::warning(this, "No Faculty", "No eligible faculty available in your scope.");
        return;
    }

    const int facultyId = assignFacultyCombo->currentData().toInt();
    const QString code = courseCodeEdit->text().trimmed().toUpper();
    const QString title = courseNameEdit->text().trimmed();
    const QString actType = activityTypeCombo->currentText().split(" (").first();
    const double weight = activityTypeCombo->currentData().toDouble();
    const QTime start = startTimeEdit->time();
    const QTime end = endTimeEdit->time();
    const QString room = roomEdit->text().trimmed().isEmpty() ? "TBD" : roomEdit->text().trimmed();
    const QString sem = semesterCombo->currentText().trimmed();

    QStringList selectedDays;
    for (QCheckBox *cb : dayCheckboxes) {
        if (cb->isChecked()) {
            selectedDays << cb->property("fullDay").toString();
        }
    }

    if (code.isEmpty() || title.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Course code and title are required.");
        return;
    }
    if (selectedDays.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Select at least one day of the week.");
        return;
    }
    if (end <= start) {
        QMessageBox::warning(this, "Invalid Slot", "End time must be strictly after start time.");
        return;
    }

    QString roomWarning;
    if (!SchedulerService::validateRoomSuitability(code, room, roomWarning)) {
        if (QMessageBox::warning(this, "Room Suitability Warning",
                                 roomWarning + "\n\nProceed with this room anyway?",
                                 QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
    }

    QString err;
    if (SchedulerService::addRecurringAssignments(facultyId, code, title, actType, weight,
                                                  selectedDays, start, end, room, sem, err)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "ASSIGN_COURSE",
                                  QString("Assigned %1 (%2 %3-%4, Room %5)")
                                      .arg(code, selectedDays.join("/"), start.toString("HH:mm"), end.toString("HH:mm"), room));
        courseCodeEdit->clear();
        courseNameEdit->clear();
        roomEdit->clear();
        emit dataChanged();
    } else {
        QMessageBox::critical(this, "Schedule Conflict Detected", err);
    }
}

void SchedulerPage::onEditAssignment() {
    const int row = assignmentsTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", "Select a schedule allocation to edit.");
        return;
    }

    const int assignId = assignmentsTable->item(row, 0)->data(Qt::UserRole).toInt();
    const Assignment current = AssignmentRepository::getAssignmentById(assignId);
    if (current.id <= 0) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Edit Course Allocation — " + current.courseCode);
    QFormLayout form(&dlg);

    QComboBox facBox;
    for (int i = 0; i < assignFacultyCombo->count(); ++i) {
        facBox.addItem(assignFacultyCombo->itemText(i), assignFacultyCombo->itemData(i));
    }
    facBox.setCurrentIndex(qMax(0, facBox.findData(current.facultyId)));

    QLineEdit codeEdit(current.courseCode);
    QLineEdit titleEdit(current.courseName);

    QComboBox actBox;
    for (int i = 0; i < activityTypeCombo->count(); ++i) {
        actBox.addItem(activityTypeCombo->itemText(i), activityTypeCombo->itemData(i));
    }
    for (int i = 0; i < actBox.count(); ++i) {
        if (actBox.itemText(i).startsWith(current.activityType)) {
            actBox.setCurrentIndex(i);
            break;
        }
    }

    QComboBox dayBox;
    dayBox.addItems({"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"});
    dayBox.setCurrentText(current.dayOfWeek);

    QTimeEdit sTime(current.startTime);
    sTime.setDisplayFormat("HH:mm");
    QTimeEdit eTime(current.endTime);
    eTime.setDisplayFormat("HH:mm");
    QLineEdit rmEdit(current.room);
    QComboBox semBox;
    for (int i = 0; i < semesterCombo->count(); ++i) semBox.addItem(semesterCombo->itemText(i));
    semBox.setEditable(true);
    semBox.setCurrentText(current.semester);

    form.addRow("Faculty:", &facBox);
    form.addRow("Course Code:", &codeEdit);
    form.addRow("Course Title:", &titleEdit);
    form.addRow("Duty Type:", &actBox);
    form.addRow("Day:", &dayBox);
    form.addRow("Start Time:", &sTime);
    form.addRow("End Time:", &eTime);
    form.addRow("Room:", &rmEdit);
    form.addRow("Semester:", &semBox);

    QDialogButtonBox btns(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&btns);
    connect(&btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;
    if (eTime.time() <= sTime.time() || codeEdit.text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Valid course code and time range required.");
        return;
    }

    QString conflict;
    if (SchedulerService::checkScheduleConflict(
            facBox.currentData().toInt(), rmEdit.text().trimmed(), semBox.currentText().trimmed(),
            dayBox.currentText(), sTime.time(), eTime.time(), conflict, assignId)) {
        QMessageBox::critical(this, "Schedule Conflict", conflict);
        return;
    }

    const QString actName = actBox.currentText().split(" (").first();
    const double weight = actBox.currentData().toDouble();
    if (AssignmentRepository::updateAssignment(
            assignId, facBox.currentData().toInt(), codeEdit.text().trimmed().toUpper(),
            titleEdit.text().trimmed(), actName, weight, dayBox.currentText(),
            sTime.time(), eTime.time(), rmEdit.text().trimmed(), semBox.currentText().trimmed())) {
        AuditRepository::logAudit(m_user.username, m_user.role, "EDIT_COURSE",
                                  QString("Updated allocation #%1 (%2)").arg(assignId).arg(codeEdit.text().trimmed()));
        emit dataChanged();
    }
}

void SchedulerPage::onDeleteAssignment() {
    const int row = assignmentsTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", "Select a schedule allocation to remove.");
        return;
    }

    const int assignId = assignmentsTable->item(row, 0)->data(Qt::UserRole).toInt();
    const QString courseInfo = assignmentsTable->item(row, 1)->text();
    AssignmentRepository::deleteAssignment(assignId);
    AuditRepository::logAudit(m_user.username, m_user.role, "REMOVE_COURSE", "Removed allocation: " + courseInfo);
    emit dataChanged();
}

void SchedulerPage::onAutoSuggest() {
    QDialog dlg(this);
    dlg.setWindowTitle("Smart Auto-Scheduler & Recommendation Engine");
    dlg.resize(700, 480);

    auto *layout = new QVBoxLayout(&dlg);
    auto *topForm = new QFormLayout();

    QComboBox courseBox;
    const QString scopeDept = (m_user.role == "HOD") ? m_user.department : "All Departments";
    const auto courses = CatalogRepository::getCourses(scopeDept);
    for (const auto &c : courses) {
        courseBox.addItem(QString("%1 — %2 (%3, %4 hrs)").arg(c.code, c.name, c.department).arg(c.defaultHours), c.code);
    }

    QComboBox facRecBox;
    auto *findSlotsBtn = new QPushButton("Find Clash-Free Slots");
    findSlotsBtn->setProperty("class", "PrimaryBtn");

    topForm->addRow("Catalog Course:", &courseBox);
    topForm->addRow("Ranked Faculty:", &facRecBox);
    topForm->addRow(findSlotsBtn);
    layout->addLayout(topForm);

    QTableWidget slotsTable;
    slotsTable.setColumnCount(5);
    slotsTable.setHorizontalHeaderLabels({"Day", "Start", "End", "Room", "Room Type & Cap"});
    slotsTable.horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    slotsTable.setSelectionBehavior(QAbstractItemView::SelectRows);
    slotsTable.setSelectionMode(QAbstractItemView::SingleSelection);
    slotsTable.setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(&slotsTable, 1);

    auto *applyBtn = new QPushButton("Apply Selected Faculty & Slot to Form");
    applyBtn->setProperty("class", "SuccessBtn");
    layout->addWidget(applyBtn);

    auto refreshFacRecs = [&]() {
        facRecBox.clear();
        const CourseInfo c = CatalogRepository::getCourseByCode(courseBox.currentData().toString());
        const auto recs = SchedulerService::recommendFaculty(c.department, semesterCombo->currentText());
        for (const auto &r : recs) {
            facRecBox.addItem(
                QString("%1 (%2) — %3 hrs free").arg(r.name, r.department).arg(r.remainingCapacity, 0, 'f', 1),
                r.facultyId
            );
        }
    };
    refreshFacRecs();
    connect(&courseBox, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, refreshFacRecs);

    connect(findSlotsBtn, &QPushButton::clicked, &dlg, [&]() {
        if (facRecBox.count() == 0) return;
        const CourseInfo c = CatalogRepository::getCourseByCode(courseBox.currentData().toString());
        const int fid = facRecBox.currentData().toInt();
        const double dur = (c.defaultHours > 0) ? c.defaultHours : 2.0;
        const auto recs = SchedulerService::recommendSlots(
            fid, semesterCombo->currentText(), dur, c.requiredRoomType, c.expectedEnrollment, 20
        );
        slotsTable.setRowCount(recs.size());
        for (int i = 0; i < recs.size(); ++i) {
            slotsTable.setItem(i, 0, new QTableWidgetItem(recs[i].dayOfWeek));
            slotsTable.setItem(i, 1, new QTableWidgetItem(recs[i].startTime.toString("HH:mm")));
            slotsTable.setItem(i, 2, new QTableWidgetItem(recs[i].endTime.toString("HH:mm")));
            slotsTable.setItem(i, 3, new QTableWidgetItem(recs[i].roomName));
            slotsTable.setItem(i, 4, new QTableWidgetItem(
                QString("%1 (Cap %2)").arg(recs[i].roomType).arg(recs[i].roomCapacity)));
        }
    });

    connect(applyBtn, &QPushButton::clicked, &dlg, [&]() {
        const int r = slotsTable.currentRow();
        if (r < 0) {
            QMessageBox::information(&dlg, "Select Slot", "Please select a recommended slot first.");
            return;
        }
        const CourseInfo c = CatalogRepository::getCourseByCode(courseBox.currentData().toString());
        const int fIdx = assignFacultyCombo->findData(facRecBox.currentData().toInt());
        if (fIdx >= 0) assignFacultyCombo->setCurrentIndex(fIdx);

        courseCodeEdit->setText(c.code);
        courseNameEdit->setText(c.name);
        for (int i = 0; i < activityTypeCombo->count(); ++i) {
            if (activityTypeCombo->itemText(i).startsWith(c.defaultActivityType)) {
                activityTypeCombo->setCurrentIndex(i);
                break;
            }
        }
        const QString day = slotsTable.item(r, 0)->text();
        for (QCheckBox *cb : dayCheckboxes) {
            cb->setChecked(cb->property("fullDay").toString() == day);
        }
        startTimeEdit->setTime(QTime::fromString(slotsTable.item(r, 1)->text(), "HH:mm"));
        endTimeEdit->setTime(QTime::fromString(slotsTable.item(r, 2)->text(), "HH:mm"));
        roomEdit->setText(slotsTable.item(r, 3)->text());
        dlg.accept();
    });

    dlg.exec();
}
