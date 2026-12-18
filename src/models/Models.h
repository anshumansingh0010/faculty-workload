#ifndef MODELS_H
#define MODELS_H

#include <QString>
#include <QTime>

struct UserAccount {
    int id = -1;
    QString username;
    QString role;         // "Admin", "HOD", "Faculty"
    QString department;   // Used when role == "HOD"
    int facultyId = -1;   // Linked faculty profile ID when role == "Faculty"
    QString linkedFacultyName;
};

struct Faculty {
    int id = -1;
    QString name;
    QString department;
    QString designation;
    double maxHours = 16.0;
};

struct Assignment {
    int id = -1;
    int facultyId = -1;
    QString facultyName;
    QString department;
    QString courseCode;
    QString courseName;
    QString activityType;
    double weightFactor = 1.0;
    QString dayOfWeek;
    QTime startTime;
    QTime endTime;
    QString room;
    double rawHours = 0.0;
    double effectiveHours = 0.0;
    QString semester;
};

struct WorkloadSummary {
    int facultyId = -1;
    QString name;
    QString department;
    QString designation;
    double maxHours = 0.0;
    double approvedReductionHours = 0.0;
    double effectiveCapacity = 0.0;
    double rawHours = 0.0;
    double effectiveHours = 0.0;
    int courseCount = 0;
};

struct DepartmentStat {
    QString department;
    int facultyCount = 0;
    double totalEffectiveHours = 0.0;
    double totalMaxCapacity = 0.0;
    double avgUtilization = 0.0;
};

struct AdjustmentRequest {
    int id = -1;
    int facultyId = -1;
    QString facultyName;
    QString department;
    QString requestType;
    double requestedHours = 0.0;
    QString reason;
    QString status;       // "Pending", "Approved", "Rejected"
    QString reviewedBy;
    QString createdAt;
    QString semester = "All Semesters";
    QString impactMode = "ReduceCapacity"; // "ReduceCapacity" | "InfoOnly"
};

struct DepartmentInfo {
    int id = -1;
    QString name;
    QString code;
};

struct SemesterInfo {
    int id = -1;
    QString name;
    QString startDate;
    QString endDate;
    bool isActive = true;
};

struct ActivityTypeInfo {
    int id = -1;
    QString name;
    double weightFactor = 1.0;
    QString colorHex = "#DBEAFE";
};

struct RoomInfo {
    int id = -1;
    QString name;
    QString building;
    int capacity = 60;
    QString roomType = "Lecture Hall";
    QString equipment;
};

struct CourseInfo {
    int id = -1;
    QString code;
    QString name;
    QString department;
    QString defaultActivityType = "Lecture";
    double defaultHours = 3.0;
    int expectedEnrollment = 40;
    QString requiredRoomType = "Lecture Hall";
};

struct AuditEntry {
    int id = -1;
    QString timestamp;
    QString username;
    QString role;
    QString action;
    QString details;
};

#endif // MODELS_H
