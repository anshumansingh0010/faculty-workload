#include "TimetablePage.h"
#include "db/AssignmentRepository.h"
#include "db/AuditRepository.h"
#include "db/CatalogRepository.h"
#include "services/SchedulerService.h"
#include "ui/ThemeManager.h"
#include "ui/widgets/TimetableGridWidget.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMap>
#include <QMessageBox>
#include <QVBoxLayout>

TimetablePage::TimetablePage(const UserAccount &user, QWidget *parent)
    : QWidget(parent), m_user(user) {
    auto *p2Layout = new QVBoxLayout(this);
    p2Layout->setContentsMargins(0, 0, 0, 0);

    auto *ttCard = new QFrame();
    ttCard->setProperty("class", "Card");
    auto *ttLayout = new QVBoxLayout(ttCard);

    auto *ttHeader = new QHBoxLayout();
    viewModeCombo = new QComboBox();
    viewModeCombo->addItems({"Faculty-Wise Timetable", "Room-Wise Timetable"});

    targetSelectorCombo = new QComboBox();
    targetSelectorCombo->setMinimumWidth(260);

    ttHeader->addWidget(new QLabel("View:"));
    ttHeader->addWidget(viewModeCombo);
    ttHeader->addWidget(targetSelectorCombo);
    ttHeader->addStretch();

    const QString hint = (m_user.role == "Faculty")
        ? "Legend: [Lecture] [Lab] [Admin/Research]"
        : "Tip: Drag & drop blocks to reschedule (clash-checked)";
    ttHeader->addWidget(new QLabel(hint));

    timetableGrid = new TimetableGridWidget();
    timetableGrid->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    timetableGrid->verticalHeader()->setVisible(false);
    timetableGrid->setInteractiveEnabled(m_user.role != "Faculty");

    for (int r = 0; r < TimetableGridWidget::kSlotCount; ++r) {
        const QTime s = TimetableGridWidget::slotStartForRow(r);
        const QTime e = s.addSecs(30 * 60);
        auto *slot = new QTableWidgetItem(QString("%1 - %2").arg(s.toString("HH:mm"), e.toString("HH:mm")));
        slot->setTextAlignment(Qt::AlignCenter);
        timetableGrid->setItem(r, 0, slot);
        timetableGrid->setRowHeight(r, 30);
    }

    ttLayout->addLayout(ttHeader);
    ttLayout->addWidget(timetableGrid);
    p2Layout->addWidget(ttCard);

    connect(viewModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TimetablePage::onModeChanged);
    connect(targetSelectorCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TimetablePage::refreshGrid);
    connect(timetableGrid, &TimetableGridWidget::assignmentDropped,
            this, &TimetablePage::onAssignmentDropped);
}

QString TimetablePage::currentMode() const {
    return viewModeCombo->currentText();
}

int TimetablePage::currentFacultyId() const {
    return (viewModeCombo->currentIndex() == 0) ? targetSelectorCombo->currentData().toInt() : -1;
}

QString TimetablePage::currentRoomName() const {
    return (viewModeCombo->currentIndex() == 1) ? targetSelectorCombo->currentData().toString() : QString();
}

void TimetablePage::onModeChanged() {
    const QVariant prevData = targetSelectorCombo->currentData();
    targetSelectorCombo->blockSignals(true);
    targetSelectorCombo->clear();

    if (viewModeCombo->currentIndex() == 0) {
        for (const auto &f : m_cachedFaculty) {
            targetSelectorCombo->addItem(QString("%1 (%2)").arg(f.name, f.department), f.id);
        }
    } else {
        for (const auto &r : CatalogRepository::getRooms()) {
            targetSelectorCombo->addItem(QString("%1 (%2, Cap %3)").arg(r.name, r.roomType).arg(r.capacity), r.name);
        }
    }

    const int idx = targetSelectorCombo->findData(prevData);
    if (idx >= 0) targetSelectorCombo->setCurrentIndex(idx);
    targetSelectorCombo->blockSignals(false);

    refreshGrid();
}

void TimetablePage::refresh(const QString &semesterFilter, const QList<Faculty> &scopedFaculty) {
    m_semesterFilter = semesterFilter;
    m_cachedFaculty = scopedFaculty;
    onModeChanged();
}

void TimetablePage::refreshGrid() {
    const bool dark = (ThemeManager::currentTheme() == ThemeManager::Theme::Dark);
    const QColor slotBg = dark ? QColor("#1E293B") : QColor("#F8FAFC");
    const QColor slotFg = dark ? QColor("#CBD5E1") : QColor("#334155");

    for (int r = 0; r < TimetableGridWidget::kSlotCount; ++r) {
        if (auto *timeCell = timetableGrid->item(r, 0)) {
            timeCell->setBackground(QBrush(slotBg));
            timeCell->setForeground(QBrush(slotFg));
        }
        for (int c = 1; c <= 6; ++c) {
            timetableGrid->setItem(r, c, new QTableWidgetItem(""));
        }
    }

    if (targetSelectorCombo->count() == 0) return;

    QList<Assignment> schedule;
    const bool isFacultyView = (viewModeCombo->currentIndex() == 0);
    if (isFacultyView) {
        schedule = AssignmentRepository::getFacultySchedule(targetSelectorCombo->currentData().toInt(), m_semesterFilter);
    } else {
        schedule = AssignmentRepository::getRoomSchedule(targetSelectorCombo->currentData().toString(), m_semesterFilter);
    }

    QMap<QString, QColor> typeColors;
    for (const auto &at : CatalogRepository::getActivityTypes()) {
        typeColors[at.name.toLower()] = QColor(at.colorHex);
    }

    const QStringList days = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

    for (const auto &a : schedule) {
        const int col = days.indexOf(a.dayOfWeek) + 1;
        if (col <= 0) continue;

        QColor bg = typeColors.value(a.activityType.toLower(), QColor("#DBEAFE"));
        if (!bg.isValid()) bg = QColor("#DBEAFE");
        QColor fg("#0F172A");

        const QString cellLabel = isFacultyView
            ? QString("%1 [%2]").arg(a.courseCode, a.room)
            : QString("%1 (%2)").arg(a.courseCode, a.facultyName);
        const QString tip = QString("%1 — %2\nFaculty: %3\nRoom: %4\nTime: %5-%6\nSemester: %7")
                                .arg(a.courseCode, a.courseName, a.facultyName, a.room,
                                     a.startTime.toString("HH:mm"), a.endTime.toString("HH:mm"), a.semester);

        for (int r = 0; r < TimetableGridWidget::kSlotCount; ++r) {
            const QTime slotStart = TimetableGridWidget::slotStartForRow(r);
            const QTime slotEnd = slotStart.addSecs(30 * 60);
            if (a.startTime < slotEnd && slotStart < a.endTime) {
                QTableWidgetItem *existing = timetableGrid->item(r, col);
                if (existing && !existing->text().isEmpty()) {
                    existing->setText(existing->text() + " | " + cellLabel);
                    existing->setToolTip(existing->toolTip() + "\n---\n" + tip);
                } else {
                    auto *item = new QTableWidgetItem(cellLabel);
                    item->setData(Qt::UserRole, a.id);
                    item->setToolTip(tip);
                    item->setTextAlignment(Qt::AlignCenter);
                    item->setBackground(QBrush(bg));
                    item->setForeground(QBrush(fg));
                    timetableGrid->setItem(r, col, item);
                }
            }
        }
    }
}

void TimetablePage::onAssignmentDropped(int assignmentId, const QString &targetDay, const QTime &targetStart) {
    if (m_user.role == "Faculty") return;

    const Assignment a = AssignmentRepository::getAssignmentById(assignmentId);
    if (a.id <= 0) return;

    const int durationSecs = a.startTime.secsTo(a.endTime);
    const QTime newEnd = targetStart.addSecs(durationSecs);
    if (newEnd > QTime(19, 0) || newEnd <= targetStart) {
        QMessageBox::warning(this, "Invalid Drop Target", "Rescheduled slot extends past 19:00.");
        return;
    }

    QString conflict;
    if (SchedulerService::checkScheduleConflict(
            a.facultyId, a.room, a.semester, targetDay, targetStart, newEnd, conflict, a.id)) {
        QMessageBox::critical(this, "Schedule Conflict", conflict);
        return;
    }

    if (AssignmentRepository::updateAssignment(
            a.id, a.facultyId, a.courseCode, a.courseName, a.activityType, a.weightFactor,
            targetDay, targetStart, newEnd, a.room, a.semester)) {
        AuditRepository::logAudit(m_user.username, m_user.role, "RESCHEDULE_DND",
                                  QString("Moved %1 to %2 %3-%4")
                                      .arg(a.courseCode, targetDay, targetStart.toString("HH:mm"), newEnd.toString("HH:mm")));
        emit dataChanged();
    }
}
