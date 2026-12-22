#include "datastore.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QCryptographicHash>
#include <QUuid>

static QString hashPassword(const QString &salt, const QString &password) {
    return QString::fromLatin1(QCryptographicHash::hash(
        (salt + password).toUtf8(), QCryptographicHash::Sha256).toHex());
}

static QJsonObject studentToJson(const StudentProfile &student) {
    QJsonObject profile;
    profile["name"] = student.name;
    profile["nationality"] = student.nationality;
    profile["degreeLevel"] = student.degreeLevel;
    profile["field"] = student.field;
    profile["preferredCountry"] = student.preferredCountry;
    profile["gpa"] = student.gpa;
    return profile;
}

static StudentProfile studentFromJson(const QJsonObject &profile) {
    StudentProfile student;
    student.name = profile["name"].toString();
    student.nationality = profile["nationality"].toString();
    student.degreeLevel = profile["degreeLevel"].toString("Masters");
    student.field = profile["field"].toString("Computer Science");
    student.preferredCountry = profile["preferredCountry"].toString("Any");
    student.gpa = profile["gpa"].toDouble();
    return student;
}

static QJsonObject scholarshipToJson(const Scholarship &s) {
    QJsonObject o;
    o["id"] = s.id; o["name"] = s.name; o["provider"] = s.provider;
    o["country"] = s.country; o["degreeLevel"] = s.degreeLevel;
    o["field"] = s.field; o["nationality"] = s.nationality;
    o["minimumGpa"] = s.minimumGpa; o["funding"] = s.funding;
    o["deadline"] = s.deadline; o["applicationUrl"] = s.applicationUrl;
    o["description"] = s.description;
    return o;
}

static Scholarship scholarshipFromJson(const QJsonObject &o) {
    Scholarship s;
    s.id = o["id"].toInt(); s.name = o["name"].toString();
    s.provider = o["provider"].toString(); s.country = o["country"].toString();
    s.degreeLevel = o["degreeLevel"].toString(); s.field = o["field"].toString();
    s.nationality = o["nationality"].toString(); s.minimumGpa = o["minimumGpa"].toDouble();
    s.funding = o["funding"].toString(); s.deadline = o["deadline"].toString();
    s.applicationUrl = o["applicationUrl"].toString(); s.description = o["description"].toString();
    return s;
}

DataStore::~DataStore() {
    clearApplications();
}

void DataStore::clearApplications() {
    ApplicationNode *currentNode = applicationHead;

    while (currentNode != nullptr) {
        ApplicationNode *nextNode = currentNode->nextNode;
        delete currentNode;
        currentNode = nextNode;
    }

    applicationHead = nullptr;
    savedApplicationCount = 0;
}

bool DataStore::hasUsers() const {
    return !userAccounts.isEmpty();
}

bool DataStore::hasActiveUser() const {
    return !currentUsername.isEmpty();
}

QString DataStore::activeUsername() const {
    return currentUsername;
}

QVector<UserSummary> DataStore::userSummaries() const {
    QVector<UserSummary> summaries;
    summaries.reserve(userAccounts.size());

    for (const UserAccount &user : userAccounts) {
        summaries.push_back({user.username, user.profile, user.suspended});
    }

    return summaries;
}

bool DataStore::isUserSuspended(const QString &username) const {
    for (const UserAccount &user : userAccounts) {
        if (user.username.compare(username.trimmed(), Qt::CaseInsensitive) == 0) {
            return user.suspended;
        }
    }

    return false;
}

bool DataStore::createUserAccount(const QString &username,
                                  const QString &password,
                                  QString *error) {
    const QString cleanUsername = username.trimmed();
    if (cleanUsername.size() < 3) {
        if (error) *error = "Username must have at least 3 characters.";
        return false;
    }

    if (password.size() < 8) {
        if (error) *error = "Password must have at least 8 characters.";
        return false;
    }

    for (int userIndex = 0; userIndex < userAccounts.size(); userIndex++) {
        if (userAccounts[userIndex].username.compare(
                cleanUsername, Qt::CaseInsensitive) == 0) {
            if (error) *error = "That username is already registered.";
            return false;
        }
    }

    updateActiveUserProfile();
    const bool isFirstUser = userAccounts.isEmpty();
    UserAccount newUser;
    newUser.username = cleanUsername;
    newUser.salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
    newUser.passwordHash = hashPassword(newUser.salt,password);
    newUser.suspended = false;
    if (isFirstUser) {
        newUser.profile = student;
    } else {
        newUser.profile = StudentProfile();
    }
    userAccounts.push_back(newUser);
    currentUsername = newUser.username;
    student = newUser.profile;

    if (isFirstUser) {
        ApplicationNode *currentNode = applicationHead;
        while (currentNode != nullptr) {
            if (currentNode->application.ownerUsername.isEmpty()) {
                currentNode->application.ownerUsername = currentUsername;
            }
            currentNode = currentNode->nextNode;
        }
    }

    if (error) error->clear();
    return true;
}

bool DataStore::loginUser(const QString &username, const QString &password) {
    const QString cleanUsername = username.trimmed();

    for (int userIndex = 0; userIndex < userAccounts.size(); userIndex++) {
        const UserAccount &user = userAccounts[userIndex];
        if (!user.suspended &&
            user.username.compare(cleanUsername, Qt::CaseInsensitive) == 0 &&
            hashPassword(user.salt,password) == user.passwordHash) {
            updateActiveUserProfile();
            currentUsername = user.username;
            student = user.profile;
            return true;
        }
    }

    return false;
}

bool DataStore::resetUserPassword(const QString &username,
                                  const QString &password,
                                  QString *error) {
    if (password.size() < 8) {
        if (error) {
            *error = "Password must have at least 8 characters.";
        }
        return false;
    }

    const QString cleanUsername = username.trimmed();
    for (UserAccount &user : userAccounts) {
        if (user.username.compare(cleanUsername, Qt::CaseInsensitive) == 0) {
            user.salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
            user.passwordHash = hashPassword(user.salt, password);
            if (error) error->clear();
            return true;
        }
    }

    if (error) {
        *error = "The student account could not be found.";
    }
    return false;
}

bool DataStore::setUserSuspended(const QString &username, bool suspended) {
    const QString cleanUsername = username.trimmed();
    for (UserAccount &user : userAccounts) {
        if (user.username.compare(cleanUsername, Qt::CaseInsensitive) == 0) {
            user.suspended = suspended;
            if (suspended &&
                currentUsername.compare(user.username, Qt::CaseInsensitive) == 0) {
                logoutUser();
            }
            return true;
        }
    }

    return false;
}

bool DataStore::removeUserAccount(const QString &username) {
    for (int userIndex = 0; userIndex < userAccounts.size(); userIndex++) {
        if (userAccounts[userIndex].username.compare(
                username, Qt::CaseInsensitive) != 0) {
            continue;
        }

        const QString removedUsername = userAccounts[userIndex].username;
        userAccounts.removeAt(userIndex);
        ApplicationNode *previousNode = nullptr;
        ApplicationNode *currentNode = applicationHead;
        while (currentNode != nullptr) {
            if (currentNode->application.ownerUsername.compare(
                    removedUsername, Qt::CaseInsensitive) == 0) {
                ApplicationNode *nodeToDelete = currentNode;
                currentNode = currentNode->nextNode;
                if (previousNode == nullptr) {
                    applicationHead = currentNode;
                } else {
                    previousNode->nextNode = currentNode;
                }
                delete nodeToDelete;
                savedApplicationCount--;
                continue;
            }
            previousNode = currentNode;
            currentNode = currentNode->nextNode;
        }
        if (currentUsername.compare(removedUsername, Qt::CaseInsensitive) == 0) {
            currentUsername.clear();
            student = StudentProfile();
        }
        return true;
    }

    return false;
}

void DataStore::logoutUser() {
    updateActiveUserProfile();
    currentUsername.clear();
    student = StudentProfile();
}

void DataStore::updateActiveUserProfile() {
    if (!hasActiveUser()) {
        return;
    }

    for (int userIndex = 0; userIndex < userAccounts.size(); userIndex++) {
        if (userAccounts[userIndex].username.compare(
                currentUsername, Qt::CaseInsensitive) == 0) {
            userAccounts[userIndex].profile = student;
            return;
        }
    }
}

int DataStore::applicationCount() const {
    if (!hasActiveUser()) {
        return 0;
    }

    int userApplicationCount = 0;
    ApplicationNode *currentNode = applicationHead;
    while (currentNode != nullptr) {
        if (currentNode->application.ownerUsername.compare(
                currentUsername, Qt::CaseInsensitive) == 0) {
            userApplicationCount++;
        }
        currentNode = currentNode->nextNode;
    }

    return userApplicationCount;
}

Application DataStore::applicationAt(int index) const {
    if (!hasActiveUser() || index < 0) {
        return Application();
    }

    ApplicationNode *currentNode = applicationHead;
    int userApplicationIndex = 0;

    while (currentNode != nullptr) {
        if (currentNode->application.ownerUsername.compare(
                currentUsername, Qt::CaseInsensitive) == 0) {
            if (userApplicationIndex == index) {
                return currentNode->application;
            }
            userApplicationIndex++;
        }
        currentNode = currentNode->nextNode;
    }

    return Application();
}

void DataStore::addApplication(const Application &application) {
    if (!hasActiveUser()) {
        return;
    }

    Application ownedApplication = application;
    ownedApplication.ownerUsername = currentUsername;
    appendApplication(ownedApplication);
}

void DataStore::appendApplication(const Application &application) {
    ApplicationNode *newNode = new ApplicationNode;
    newNode->application = application;

    if (applicationHead == nullptr) {
        applicationHead = newNode;
    } else {
        ApplicationNode *lastNode = applicationHead;
        while (lastNode->nextNode != nullptr) {
            lastNode = lastNode->nextNode;
        }
        lastNode->nextNode = newNode;
    }

    savedApplicationCount++;
}

bool DataStore::setApplicationStatus(int index, const QString &status) {
    if (index < 0 || index >= applicationCount()) {
        return false;
    }

    ApplicationNode *currentNode = applicationHead;
    int userApplicationIndex = 0;
    while (currentNode != nullptr) {
        if (currentNode->application.ownerUsername.compare(
                currentUsername, Qt::CaseInsensitive) == 0) {
            if (userApplicationIndex == index) {
                currentNode->application.status = status;
                return true;
            }
            userApplicationIndex++;
        }
        currentNode = currentNode->nextNode;
    }

    return false;
}

bool DataStore::removeApplicationAt(int index, Application *removedApplication) {
    if (index < 0 || index >= applicationCount() || removedApplication == nullptr) {
        return false;
    }

    ApplicationNode *previousNode = nullptr;
    ApplicationNode *currentNode = applicationHead;
    int userApplicationIndex = 0;

    while (currentNode != nullptr) {
        if (currentNode->application.ownerUsername.compare(
                currentUsername, Qt::CaseInsensitive) == 0) {
            if (userApplicationIndex == index) {
                if (previousNode == nullptr) {
                    applicationHead = currentNode->nextNode;
                } else {
                    previousNode->nextNode = currentNode->nextNode;
                }

                *removedApplication = currentNode->application;
                delete currentNode;
                savedApplicationCount--;
                return true;
            }
            userApplicationIndex++;
        }

        previousNode = currentNode;
        currentNode = currentNode->nextNode;
    }

    return false;
}

bool DataStore::insertApplicationAt(int index, const Application &application) {
    if (!hasActiveUser() || index < 0 || index > applicationCount()) {
        return false;
    }

    ApplicationNode *newNode = new ApplicationNode;
    newNode->application = application;
    newNode->application.ownerUsername = currentUsername;

    ApplicationNode *previousNode = nullptr;
    ApplicationNode *currentNode = applicationHead;
    int userApplicationIndex = 0;

    while (currentNode != nullptr) {
        if (currentNode->application.ownerUsername.compare(
                currentUsername, Qt::CaseInsensitive) == 0) {
            if (userApplicationIndex == index) {
                break;
            }
            userApplicationIndex++;
        }

        previousNode = currentNode;
        currentNode = currentNode->nextNode;
    }

    newNode->nextNode = currentNode;
    if (previousNode == nullptr) {
        applicationHead = newNode;
    } else {
        previousNode->nextNode = newNode;
    }

    savedApplicationCount++;
    return true;
}

QString DataStore::dataFilePath() const {
    const QString applicationDir =
        QCoreApplication::applicationDirPath();
    QDir projectDir(applicationDir);

    while (true) {
        if (QFileInfo(projectDir.filePath("CMakeLists.txt")).isFile()) {
            return projectDir.filePath("scholarmatch-data.json");
        }

        const QString currentPath = projectDir.absolutePath();
        if (!projectDir.cdUp() || projectDir.absolutePath() == currentPath) {
            break;
        }
    }

    return QDir(applicationDir).filePath("scholarmatch-data.json");
}

int DataStore::nextScholarshipId() const {
    int maximum = 0;
    for (const auto &s : scholarships) maximum = qMax(maximum, s.id);
    return maximum + 1;
}

void DataStore::addDemoDataIfEmpty() {
    if (!scholarships.isEmpty()) return;
    scholarships = {
        {1, "DAAD Study Scholarship (Demo)", "DAAD", "Germany", "Masters",
         "Computer Science", "Any", 3.0, "Fully Funded", "2027-06-30", "",
         "Demonstration record. Confirm current details on the official provider website."},
        {2, "Chevening Scholarship (Demo)", "Chevening", "United Kingdom", "Masters",
         "Any", "Any", 3.0, "Fully Funded", "2027-11-15", "",
         "Demonstration record. Check official eligibility and work-experience requirements."},
        {3, "Fulbright Graduate Award (Demo)", "Fulbright", "United States", "Masters",
         "Any", "Pakistani", 3.0, "Fully Funded", "2027-09-20", "",
         "Demonstration record. Requirements vary by country and annual program."},
        {4, "Erasmus Mundus Joint Masters (Demo)", "European Union", "Europe", "Masters",
         "Computer Science", "Any", 2.8, "Fully Funded", "2027-01-10", "",
         "Demonstration record. Each joint master's program has its own requirements."},
        {5, "Commonwealth Scholarship (Demo)", "Commonwealth", "United Kingdom", "PhD",
         "Any", "Pakistani", 3.2, "Fully Funded", "2027-12-05", "",
         "Demonstration record. Check current country and course eligibility."},
        {6, "University Merit Award (Demo)", "Example University", "Canada", "Bachelors",
         "Any", "Any", 3.4, "Partial Funding", "2027-08-15", "",
         "Fictional example for testing the application."}
    };
}

bool DataStore::load(QString *error) {
    const QString projectDataPath = dataFilePath();
    QFile file(projectDataPath);

    if (!file.exists()) {
        const QString oldDataPath = QDir(
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                        .filePath("scholarmatch-data.json");
        QFile oldFile(oldDataPath);
        if (oldFile.exists()) {
            if (!oldFile.rename(projectDataPath)) {
                if (!oldFile.copy(projectDataPath)) {
                    if (error) {
                        *error = "Could not move existing data into the project folder: " +
                                 oldFile.errorString();
                    }
                    return false;
                }
                if (!oldFile.remove() && error) {
                    *error = "Data was copied into the project folder, but the old copy "
                             "could not be removed: " + oldFile.errorString();
                }
            }
        } else {
            addDemoDataIfEmpty();
            return save(error);
        }
    }

    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        addDemoDataIfEmpty();
        return false;
    }
    QJsonParseError parseError;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) *error = "Could not read saved data: " + parseError.errorString();
        addDemoDataIfEmpty();
        return false;
    }
    const QJsonObject root = doc.object();
    const QJsonObject p = root["student"].toObject();
    student = studentFromJson(p);
    currentUsername.clear();
    userAccounts.clear();
    for (const auto &userValue : root["users"].toArray()) {
        const QJsonObject userObject = userValue.toObject();
        UserAccount user;
        user.username = userObject["username"].toString();
        user.salt = userObject["salt"].toString();
        user.passwordHash = userObject["passwordHash"].toString();
        user.profile = studentFromJson(userObject["profile"].toObject());
        user.suspended = userObject["suspended"].toBool();
        if (!user.username.isEmpty() && !user.salt.isEmpty() &&
            !user.passwordHash.isEmpty()) {
            userAccounts.push_back(user);
        }
    }
    if (hasUsers()) {
        student = StudentProfile();
    }

    const QJsonObject admin = root["admin"].toObject();
    adminUsername = admin["username"].toString();
    adminSalt = admin["salt"].toString();
    adminPasswordHash = admin["passwordHash"].toString();

    scholarships.clear();
    for (const auto &v : root["scholarships"].toArray())
        scholarships.push_back(scholarshipFromJson(v.toObject()));

    clearApplications();
    for (const auto &v : root["applications"].toArray()) {
        const auto o = v.toObject();
        Application application;
        application.scholarshipId = o["scholarshipId"].toInt();
        application.scholarshipName = o["scholarshipName"].toString();
        application.status = o["status"].toString("Preparing");
        application.notes = o["notes"].toString();
        application.ownerUsername = o["ownerUsername"].toString();
        if (application.ownerUsername.isEmpty() && hasUsers()) {
            application.ownerUsername = userAccounts[0].username;
        }
        appendApplication(application);
    }
    addDemoDataIfEmpty();
    return true;
}

bool DataStore::save(QString *error) const {
    QJsonObject root;
    root["student"] = studentToJson(student);

    QJsonArray userArray;
    for (int userIndex = 0; userIndex < userAccounts.size(); userIndex++) {
        const UserAccount &user = userAccounts[userIndex];
        QJsonObject userObject;
        userObject["username"] = user.username;
        userObject["salt"] = user.salt;
        userObject["passwordHash"] = user.passwordHash;
        userObject["suspended"] = user.suspended;
        if (user.username.compare(currentUsername, Qt::CaseInsensitive) == 0) {
            userObject["profile"] = studentToJson(student);
        } else {
            userObject["profile"] = studentToJson(user.profile);
        }
        userArray.append(userObject);
    }
    root["users"] = userArray;

    QJsonObject admin;
    admin["username"] = adminUsername;
    admin["salt"] = adminSalt;
    admin["passwordHash"] = adminPasswordHash;
    root["admin"] = admin;

    QJsonArray scholarshipArray;
    for (const auto &s : scholarships) scholarshipArray.append(scholarshipToJson(s));
    root["scholarships"] = scholarshipArray;

    QJsonArray applicationArray;
    ApplicationNode *currentNode = applicationHead;
    while (currentNode != nullptr) {
        const Application a = currentNode->application;
        QJsonObject o;
        o["scholarshipId"] = a.scholarshipId; o["scholarshipName"] = a.scholarshipName;
        o["status"] = a.status; o["notes"] = a.notes;
        o["ownerUsername"] = a.ownerUsername;
        applicationArray.append(o);
        currentNode = currentNode->nextNode;
    }
    root["applications"] = applicationArray;

    QSaveFile file(dataFilePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = file.errorString();
        return false;
    }
    const QByteArray json = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(json) != json.size()) {
        if (error) *error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

bool DataStore::hasAdminAccount() const {
    return !adminUsername.isEmpty() && !adminSalt.isEmpty() &&
           !adminPasswordHash.isEmpty();
}

bool DataStore::verifyAdminLogin(const QString &username,
                                const QString &password) const {
    return hasAdminAccount() && username == adminUsername &&
           hashPassword(adminSalt, password) == adminPasswordHash;
}

void DataStore::setAdminCredentials(const QString &username,
                                    const QString &password) {
    adminUsername = username;
    adminSalt = QUuid::createUuid().toString(QUuid::WithoutBraces);
    adminPasswordHash = hashPassword(adminSalt, password);
}

void DataStore::clearAdminCredentials() {
    adminUsername.clear();
    adminSalt.clear();
    adminPasswordHash.clear();
}
