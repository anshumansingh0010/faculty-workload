#include "TimetableGridWidget.h"

#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>

TimetableGridWidget::TimetableGridWidget(QWidget *parent)
    : QTableWidget(kSlotCount, 7, parent) {
    setHorizontalHeaderLabels({
        "Time Slot", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
    });
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setSelectionMode(QAbstractItemView::SingleSelection);
}

void TimetableGridWidget::setInteractiveEnabled(bool enabled) {
    m_interactive = enabled;
    setDragEnabled(enabled);
    setAcceptDrops(enabled);
    setDropIndicatorShown(enabled);
    setDragDropMode(enabled ? QAbstractItemView::DragDrop : QAbstractItemView::NoDragDrop);
}

QTime TimetableGridWidget::slotStartForRow(int row) {
    const int totalMinutes = 8 * 60 + row * 30;
    return QTime(totalMinutes / 60, totalMinutes % 60);
}

void TimetableGridWidget::startDrag(Qt::DropActions) {
    if (!m_interactive) return;
    QTableWidgetItem *item = currentItem();
    if (!item || currentColumn() <= 0) return;

    const int assignId = item->data(Qt::UserRole).toInt();
    if (assignId <= 0) return;

    auto *mime = new QMimeData();
    mime->setData("application/x-faculty-assignment-id", QByteArray::number(assignId));

    auto *drag = new QDrag(this);
    drag->setMimeData(mime);
    drag->exec(Qt::MoveAction);
}

void TimetableGridWidget::dragEnterEvent(QDragEnterEvent *event) {
    if (m_interactive && event->mimeData()->hasFormat("application/x-faculty-assignment-id")) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void TimetableGridWidget::dragMoveEvent(QDragMoveEvent *event) {
    if (!m_interactive || !event->mimeData()->hasFormat("application/x-faculty-assignment-id")) {
        event->ignore();
        return;
    }
    const QModelIndex idx = indexAt(event->position().toPoint());
    if (idx.isValid() && idx.column() >= 1 && idx.column() <= 6) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void TimetableGridWidget::dropEvent(QDropEvent *event) {
    if (!m_interactive || !event->mimeData()->hasFormat("application/x-faculty-assignment-id")) {
        event->ignore();
        return;
    }
    const QModelIndex idx = indexAt(event->position().toPoint());
    if (!idx.isValid() || idx.column() < 1 || idx.column() > 6) {
        event->ignore();
        return;
    }

    const int assignId = event->mimeData()->data("application/x-faculty-assignment-id").toInt();
    const QStringList days = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    const QString targetDay = days[idx.column() - 1];
    const QTime targetStart = slotStartForRow(idx.row());

    event->acceptProposedAction();
    emit assignmentDropped(assignId, targetDay, targetStart);
}
