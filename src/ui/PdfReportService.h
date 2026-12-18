#ifndef PDFREPORTSERVICE_H
#define PDFREPORTSERVICE_H

#include "models/Models.h"
#include <QList>
#include <QString>

class PdfReportService {
public:
    static bool exportWorkloadSummaryPdf(const QString &filePath,
                                         const QString &title,
                                         const QList<WorkloadSummary> &summaries,
                                         QString &errorMsg);

    static bool exportTimetablePdf(const QString &filePath,
                                   const QString &title,
                                   const QList<Assignment> &schedule,
                                   QString &errorMsg);
};

#endif // PDFREPORTSERVICE_H
