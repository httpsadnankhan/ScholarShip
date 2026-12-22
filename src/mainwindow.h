#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "datastore.h"

class QStackedWidget;
class QButtonGroup;
class QTableWidget;
class QLabel;
class QLineEdit;
class QComboBox;
class QDoubleSpinBox;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private:
    DataStore store;
    QStackedWidget *pages = nullptr;
    QButtonGroup *navigationButtons = nullptr;
    QTableWidget *scholarshipTable = nullptr;
    QTableWidget *matchTable = nullptr;
    QTableWidget *applicationTable = nullptr;
    QTableWidget *dashboardScholarshipTable = nullptr;
    QTableWidget *manageTable = nullptr;
    QTableWidget *userTable = nullptr;
    QLabel *adminStats = nullptr;
    QLabel *userStats = nullptr;
    QLabel *accountStatus = nullptr;
    QLabel *workspaceSection = nullptr;
    QLabel *managementSection = nullptr;
    QVector<QLabel *> dashboardValueLabels;
    bool adminLoggedIn = false;
    QLineEdit *profileNameEdit = nullptr;
    QLineEdit *profileNationalityEdit = nullptr;
    QComboBox *profileDegreeEdit = nullptr;
    QLineEdit *profileFieldEdit = nullptr;
    QComboBox *profileCountryEdit = nullptr;
    QDoubleSpinBox *profileGpaEdit = nullptr;

    QWidget *makeDashboard();
    QWidget *makeProfilePage();
    QWidget *makeScholarshipPage();
    QWidget *makeEligibilityPage();
    QWidget *makeApplicationsPage();
    QWidget *makeManagePage();

    bool openUserAccountDialog();
    bool ensureUserIsSignedIn();
    void refreshUserPages();
    void refreshProfileFields();
    void showScholarshipDetails(int row);
    void refreshScholarships(const QString &keyword = "");
    void refreshMatches();
    void refreshApplications();
    void refreshDashboard();
    void refreshUsers();
    void reloadDataAfterSaveFailure();
    void resetSelectedUserPassword();
    void toggleSelectedUserSuspension();
    void deleteSelectedUser();
    bool saveData();
    void navigateToPage(int index);
    void setAdminMode(bool enabled);
    void updateNavigationForRole();
    void refreshAccountStatus();
    void openSelectedApplicationUrl(QTableWidget *table);
    void addScholarshipDialog();
    void editSelectedScholarship();
    void deleteSelectedScholarship();
    void addSelectedToApplications();
};

#endif
