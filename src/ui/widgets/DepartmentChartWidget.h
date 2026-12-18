#ifndef DEPARTMENTCHARTWIDGET_H
#define DEPARTMENTCHARTWIDGET_H

#include "models/Models.h"
#include <QList>
#include <QWidget>

class DepartmentChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit DepartmentChartWidget(QWidget *parent = nullptr);
    void setStats(const QList<DepartmentStat> &stats);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<DepartmentStat> m_stats;
};

#endif // DEPARTMENTCHARTWIDGET_H
