#include "DepartmentChartWidget.h"
#include "ui/ThemeManager.h"
#include <QPainter>

DepartmentChartWidget::DepartmentChartWidget(QWidget *parent) : QWidget(parent) {
    setMinimumHeight(185);
}

void DepartmentChartWidget::setStats(const QList<DepartmentStat> &stats) {
    m_stats = stats;
    update();
}

void DepartmentChartWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const bool dark = (ThemeManager::currentTheme() == ThemeManager::Theme::Dark);
    const QColor bgColor = dark ? QColor("#111827") : Qt::white;
    const QColor titleColor = dark ? QColor("#F1F5F9") : QColor("#0F172A");
    const QColor labelColor = dark ? QColor("#CBD5E1") : QColor("#334155");
    const QColor trackColor = dark ? QColor("#1E293B") : QColor("#F1F5F9");
    const QColor emptyColor = dark ? QColor("#94A3B8") : QColor("#64748B");

    p.fillRect(rect(), bgColor);

    if (m_stats.isEmpty()) {
        p.setPen(emptyColor);
        p.drawText(rect(), Qt::AlignCenter, "No departmental workload data available for current filter.");
        return;
    }

    const int leftMargin = 145;
    const int rightMargin = 85;
    const int topMargin = 28;
    const int rowHeight = 32;
    const int barHeight = 18;
    const int chartWidth = width() - leftMargin - rightMargin;

    if (chartWidth <= 50) return;

    p.setPen(titleColor);
    QFont titleFont = p.font();
    titleFont.setBold(true);
    titleFont.setPointSize(10);
    p.setFont(titleFont);
    p.drawText(12, 18, "Department Capacity Utilization (%) — Dashed Line = 100% Cap");

    const double maxScale = 125.0;
    const int capX = leftMargin + static_cast<int>((100.0 / maxScale) * chartWidth);
    QPen capPen(QColor("#DC2626"), 1.5, Qt::DashLine);
    p.setPen(capPen);
    p.drawLine(capX, topMargin - 4, capX, topMargin + m_stats.size() * rowHeight);

    QFont labelFont = p.font();
    labelFont.setBold(false);
    labelFont.setPointSize(9);
    p.setFont(labelFont);

    for (int i = 0; i < m_stats.size(); ++i) {
        const auto &st = m_stats[i];
        const int y = topMargin + i * rowHeight;

        p.setPen(labelColor);
        p.drawText(QRect(10, y, leftMargin - 18, barHeight + 4),
                   Qt::AlignVCenter | Qt::AlignRight, st.department);

        QRect trackRect(leftMargin, y + 2, chartWidth, barHeight);
        p.setPen(Qt::NoPen);
        p.setBrush(trackColor);
        p.drawRoundedRect(trackRect, 5, 5);

        const double clampedPct = qMin(maxScale, st.avgUtilization);
        const int fillW = static_cast<int>((clampedPct / maxScale) * chartWidth);
        const QColor barColor = (st.avgUtilization > 100.0) ? QColor("#DC2626")
                              : (st.avgUtilization >= 80.0) ? QColor("#16A34A")
                                                            : QColor("#2563EB");
        if (fillW > 0) {
            QRect fillRect(leftMargin, y + 2, fillW, barHeight);
            p.setBrush(barColor);
            p.drawRoundedRect(fillRect, 5, 5);
        }

        p.setPen(titleColor);
        p.drawText(QRect(leftMargin + chartWidth + 8, y, rightMargin - 10, barHeight + 4),
                   Qt::AlignVCenter | Qt::AlignLeft,
                   QString("%1%").arg(st.avgUtilization, 0, 'f', 1));
    }
}
