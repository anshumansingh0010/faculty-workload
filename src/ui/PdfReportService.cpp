#include "PdfReportService.h"

#include <QDateTime>
#include <QPageLayout>
#include <QPrinter>
#include <QTextDocument>

namespace {
bool renderHtmlToPdf(const QString &filePath, const QString &html, bool landscape, QString &errorMsg) {
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(filePath);
    printer.setPageOrientation(landscape ? QPageLayout::Landscape : QPageLayout::Portrait);

    QTextDocument doc;
    doc.setHtml(html);
    doc.print(&printer);
    if (printer.printerState() == QPrinter::Error) {
        errorMsg = "Failed to write PDF file.";
        return false;
    }
    return true;
}
} // namespace

bool PdfReportService::exportWorkloadSummaryPdf(const QString &filePath,
                                                const QString &title,
                                                const QList<WorkloadSummary> &summaries,
                                                QString &errorMsg) {
    QString html = QString(R"(
        <html><head><style>
            body { font-family: sans-serif; font-size: 10pt; color: #0F172A; }
            h1 { font-size: 15pt; color: #1E3A8A; margin-bottom: 4px; }
            p.meta { font-size: 9pt; color: #64748B; margin-top: 0; }
            table { width: 100%; border-collapse: collapse; margin-top: 10px; }
            th, td { border: 1px solid #CBD5E1; padding: 6px 8px; text-align: left; }
            th { background-color: #F1F5F9; font-weight: bold; }
        </style></head><body>
        <h1>%1</h1>
        <p class='meta'>Generated: %2</p>
        <table>
            <tr>
                <th>Faculty</th><th>Department</th><th>Designation</th>
                <th>Courses</th><th>Raw Hrs</th><th>Eff. Hrs</th><th>Eff. Cap</th><th>Util %</th><th>Status</th>
            </tr>
    )").arg(title.toHtmlEscaped(), QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"));

    for (const auto &ws : summaries) {
        const double util = (ws.effectiveCapacity > 0) ? (ws.effectiveHours / ws.effectiveCapacity) * 100.0 : 0.0;
        const QString status = (ws.effectiveHours > ws.effectiveCapacity) ? "OVERLOADED"
                             : (ws.effectiveHours >= 0.8 * ws.effectiveCapacity) ? "Optimal"
                                                                               : "Underloaded";
        html += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td><td>%8%</td><td>%9</td></tr>")
                    .arg(ws.name.toHtmlEscaped(), ws.department.toHtmlEscaped(), ws.designation.toHtmlEscaped())
                    .arg(ws.courseCount)
                    .arg(ws.rawHours, 0, 'f', 1)
                    .arg(ws.effectiveHours, 0, 'f', 2)
                    .arg(ws.effectiveCapacity, 0, 'f', 1)
                    .arg(util, 0, 'f', 1)
                    .arg(status);
    }
    html += "</table></body></html>";
    return renderHtmlToPdf(filePath, html, true, errorMsg);
}

bool PdfReportService::exportTimetablePdf(const QString &filePath,
                                          const QString &title,
                                          const QList<Assignment> &schedule,
                                          QString &errorMsg) {
    QString html = QString(R"(
        <html><head><style>
            body { font-family: sans-serif; font-size: 10pt; color: #0F172A; }
            h1 { font-size: 15pt; color: #1E3A8A; margin-bottom: 4px; }
            p.meta { font-size: 9pt; color: #64748B; margin-top: 0; }
            table { width: 100%; border-collapse: collapse; margin-top: 10px; }
            th, td { border: 1px solid #CBD5E1; padding: 6px 8px; text-align: left; }
            th { background-color: #F1F5F9; font-weight: bold; }
        </style></head><body>
        <h1>%1</h1>
        <p class='meta'>Generated: %2</p>
        <table>
            <tr>
                <th>Day</th><th>Time</th><th>Course</th><th>Type</th><th>Faculty</th><th>Room</th><th>Semester</th>
            </tr>
    )").arg(title.toHtmlEscaped(), QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"));

    for (const auto &a : schedule) {
        html += QString("<tr><td>%1</td><td>%2 - %3</td><td>%4 - %5</td><td>%6</td><td>%7</td><td>%8</td><td>%9</td></tr>")
                    .arg(a.dayOfWeek, a.startTime.toString("HH:mm"), a.endTime.toString("HH:mm"),
                         a.courseCode.toHtmlEscaped(), a.courseName.toHtmlEscaped(),
                         a.activityType.toHtmlEscaped(), a.facultyName.toHtmlEscaped(),
                         a.room.toHtmlEscaped(), a.semester.toHtmlEscaped());
    }
    html += "</table></body></html>";
    return renderHtmlToPdf(filePath, html, true, errorMsg);
}
