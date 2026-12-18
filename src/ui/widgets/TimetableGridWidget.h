#ifndef TIMETABLEGRIDWIDGET_H
#define TIMETABLEGRIDWIDGET_H

#include <QTableWidget>
#include <QTime>

class TimetableGridWidget : public QTableWidget {
    Q_OBJECT
public:
    explicit TimetableGridWidget(QWidget *parent = nullptr);
    void setInteractiveEnabled(bool enabled);

    static constexpr int kSlotCount = 21; // 08:00 to 18:30 in 30-min steps
    static QTime slotStartForRow(int row);

signals:
    void assignmentDropped(int assignmentId, const QString &targetDay, const QTime &targetStart);

protected:
    void startDrag(Qt::DropActions supportedActions) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    bool m_interactive = false;
};

#endif // TIMETABLEGRIDWIDGET_H
