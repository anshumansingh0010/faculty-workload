#ifndef REQUESTSPAGE_H
#define REQUESTSPAGE_H

#include "models/Models.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTextEdit>
#include <QWidget>

class RequestsPage : public QWidget {
    Q_OBJECT
public:
    explicit RequestsPage(const UserAccount &user, QWidget *parent = nullptr);
    int refresh(const QString &deptFilter, const QList<Faculty> &scopedFaculty);

signals:
    void dataChanged();

private slots:
    void onSubmitRequest();
    void onApproveRequest();
    void onRejectRequest();

private:
    UserAccount m_user;
    QComboBox *reqFacultyCombo;
    QComboBox *reqTypeCombo;
    QComboBox *reqSemesterCombo;
    QComboBox *reqImpactCombo;
    QDoubleSpinBox *reqHoursSpin;
    QTextEdit *reqReasonEdit;
    QTableWidget *requestsTable;
    QPushButton *approveReqBtn;
    QPushButton *rejectReqBtn;
};

#endif // REQUESTSPAGE_H
