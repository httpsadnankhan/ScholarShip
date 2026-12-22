#ifndef DATASTORE_H
#define DATASTORE_H

#include "models.h"
#include <QVector>
#include <QString>

class DataStore {
public:
    DataStore() = default;
    ~DataStore();

    DataStore(const DataStore &) = delete;
    DataStore &operator=(const DataStore &) = delete;

    QVector<Scholarship> scholarships;
    StudentProfile student;

    bool load(QString *error = nullptr);
    bool save(QString *error = nullptr) const;
    QString dataFilePath() const;
    int nextScholarshipId() const;
    void addDemoDataIfEmpty();
    bool hasUsers() const;
    bool hasActiveUser() const;
    QString activeUsername() const;
    QVector<UserSummary> userSummaries() const;
    bool isUserSuspended(const QString &username) const;
    bool createUserAccount(const QString &username, const QString &password,
                           QString *error = nullptr);
    bool loginUser(const QString &username, const QString &password);
    bool resetUserPassword(const QString &username, const QString &password,
                           QString *error = nullptr);
    bool setUserSuspended(const QString &username, bool suspended);
    bool removeUserAccount(const QString &username);
    void logoutUser();
    void updateActiveUserProfile();
    int applicationCount() const;
    Application applicationAt(int index) const;
    void addApplication(const Application &application);
    bool setApplicationStatus(int index, const QString &status);
    bool removeApplicationAt(int index, Application *removedApplication);
    bool insertApplicationAt(int index, const Application &application);
    bool hasAdminAccount() const;
    bool verifyAdminLogin(const QString &username, const QString &password) const;
    void setAdminCredentials(const QString &username, const QString &password);
    void clearAdminCredentials();

private:
    struct ApplicationNode {
        Application application;
        ApplicationNode *nextNode = nullptr;
    };

    ApplicationNode *applicationHead = nullptr;
    int savedApplicationCount = 0;
    QVector<UserAccount> userAccounts;
    QString currentUsername;
    QString adminUsername;
    QString adminSalt;
    QString adminPasswordHash;
    void clearApplications();
    void appendApplication(const Application &application);
};

#endif
