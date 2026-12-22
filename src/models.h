#ifndef MODELS_H
#define MODELS_H

#include <QString>
#include <QStringList>

struct StudentProfile {
    QString name;
    QString nationality;
    QString degreeLevel = "Masters";
    QString field = "Computer Science";
    QString preferredCountry = "Any";
    double gpa = 0.0;
};

struct UserAccount {
    QString username;
    QString salt;
    QString passwordHash;
    StudentProfile profile;
    bool suspended = false;
};

struct UserSummary {
    QString username;
    StudentProfile profile;
    bool suspended = false;
};

struct Scholarship {
    int id = 0;
    QString name;
    QString provider;
    QString country;
    QString degreeLevel;
    QString field;
    QString nationality;
    double minimumGpa = 0.0;
    QString funding;
    QString deadline; // ISO format: YYYY-MM-DD
    QString applicationUrl;
    QString description;
};

struct Application {
    int scholarshipId = 0;
    QString scholarshipName;
    QString status = "Preparing";
    QString notes;
    QString ownerUsername;
};

struct EligibilityResult {
    int scholarshipId = 0;
    QString scholarshipName;
    QString status; // Eligible, Not eligible, Needs information, Expired
    QStringList reasons;
    int relevanceScore = 0;
};

#endif
