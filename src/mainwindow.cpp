#include "mainwindow.h"
#include "dsa.h"

#include <QApplication>
#include <QButtonGroup>
#include <QDate>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <QGroupBox>
#include <QTextEdit>
#include <QAbstractItemView>
#include <QDesktopServices>
#include <QFrame>
#include <QGridLayout>
#include <QUrl>

static QLabel *heading(const QString &text) {
    auto *label = new QLabel(text);
    label->setObjectName("pageHeading");
    return label;
}
static QPushButton *actionButton(const QString &text, const QString &kind = "primary") {
    auto *b = new QPushButton(text);
    b->setProperty("kind", kind);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}
static void styleTable(QTableWidget *t) {
    t->setAlternatingRowColors(true);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setFocusPolicy(Qt::StrongFocus);
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->setDefaultSectionSize(42);
    t->setShowGrid(false);
}
static void setCell(QTableWidget *t, int row, int col, const QString &value) {
    t->setItem(row, col, new QTableWidgetItem(value));
}
static bool scholarshipForm(QWidget *parent, const Scholarship &current,
                            Scholarship *updated, const QString &windowTitle) {
    QDialog dialog(parent);
    dialog.setWindowTitle(windowTitle);
    QFormLayout form(&dialog);
    QLineEdit name(current.name), provider(current.provider), country(current.country);
    QLineEdit degree(current.degreeLevel), field(current.field), nationality(current.nationality);
    QLineEdit funding(current.funding), applicationUrl(current.applicationUrl);
    QDate initialDeadline = QDate::fromString(current.deadline, "yyyy-MM-dd");
    if (!initialDeadline.isValid()) initialDeadline = QDate::currentDate();
    QDateEdit deadline(initialDeadline);
    deadline.setCalendarPopup(true);
    deadline.setDisplayFormat("yyyy-MM-dd");
    QDoubleSpinBox minimumGpa;
    minimumGpa.setRange(0,4);
    minimumGpa.setDecimals(2);
    minimumGpa.setValue(current.minimumGpa);
    QTextEdit description;
    description.setPlainText(current.description);
    form.addRow("Scholarship name *",&name);
    form.addRow("Provider / organization *",&provider);
    form.addRow("Country *",&country);
    form.addRow("Degree level *",&degree);
    form.addRow("Field of study (or Any) *",&field);
    form.addRow("Eligible nationality (or Any) *",&nationality);
    form.addRow("Minimum GPA (4.0 scale)",&minimumGpa);
    form.addRow("Funding *",&funding);
    form.addRow("Deadline *",&deadline);
    form.addRow("Official application URL *",&applicationUrl);
    form.addRow("Description *",&description);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);
    form.addRow(buttons);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return false;

    const QStringList requiredValues = {
        name.text(), provider.text(), country.text(), degree.text(), field.text(),
        nationality.text(), funding.text(), applicationUrl.text(),
        description.toPlainText()
    };
    for (const QString &value : requiredValues) {
        if (value.trimmed().isEmpty()) {
            QMessageBox::warning(parent,"Missing details",
                                 "Please complete every field marked with an asterisk.");
            return false;
        }
    }
    const QUrl url(applicationUrl.text().trimmed(), QUrl::StrictMode);
    if (!url.isValid() || (url.scheme() != "https" && url.scheme() != "http") ||
        url.host().isEmpty()) {
        QMessageBox::warning(parent,"Invalid application URL",
                             "Enter a complete application URL beginning with http:// or https://.");
        return false;
    }

    *updated = current;
    updated->name = name.text().trimmed();
    updated->provider = provider.text().trimmed();
    updated->country = country.text().trimmed();
    updated->degreeLevel = degree.text().trimmed();
    updated->field = field.text().trimmed();
    updated->nationality = nationality.text().trimmed();
    updated->minimumGpa = minimumGpa.value();
    updated->funding = funding.text().trimmed();
    updated->deadline = deadline.date().toString("yyyy-MM-dd");
    updated->applicationUrl = url.toString();
    updated->description = description.toPlainText().trimmed();
    return true;
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("ScholarMatch AI | Scholarship Management");
    setMinimumSize(1050, 680);
    resize(1280, 800);

    QString error;
    store.load(&error);
    if (!error.isEmpty()) QMessageBox::warning(this, "Data notice", error);

    auto *central = new QWidget;
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0,0,0,0);
    root->setSpacing(0);
    setCentralWidget(central);

    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(235);
    auto *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(16,26,16,22);
    side->setSpacing(7);

    auto *brand = new QLabel("ScholarMatch\n<span style='color:#60A5FA'>AI</span>");
    brand->setObjectName("brand");
    brand->setTextFormat(Qt::RichText);
    side->addWidget(brand);
    auto *tag = new QLabel("SCHOLARSHIP COMPANION");
    tag->setObjectName("sideTag");
    side->addWidget(tag);
    side->addSpacing(26);

    pages = new QStackedWidget;
    pages->addWidget(makeDashboard());
    pages->addWidget(makeProfilePage());
    pages->addWidget(makeScholarshipPage());
    pages->addWidget(makeEligibilityPage());
    pages->addWidget(makeApplicationsPage());
    pages->addWidget(makeManagePage());

    const QStringList names = {"Dashboard","My Profile","Find Scholarships",
                               "Eligibility Checker","My Applications","Admin Dashboard"};
    navigationButtons = new QButtonGroup(this);
    navigationButtons->setExclusive(true);
    for (int i=0; i<names.size(); ++i) {
        if (i == 0 || i == 5) {
            auto *section = new QLabel(i == 0 ? "WORKSPACE" : "MANAGEMENT");
            section->setObjectName("navSection");
            if (i == 0) {
                workspaceSection = section;
            } else {
                managementSection = section;
            }
            side->addWidget(section);
            if (i == 5) {
                side->addSpacing(10);
            }
        }
        auto *button = new QPushButton(names[i]);
        button->setObjectName("navButton");
        button->setCheckable(true);
        navigationButtons->addButton(button, i);
        button->setCursor(Qt::PointingHandCursor);
        side->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this,i]() {
            if (i < 5 && !ensureUserIsSignedIn()) {
                navigateToPage(pages->currentIndex());
                return;
            }
            if (i == 5 && !adminLoggedIn) {
                navigateToPage(pages->currentIndex());
                return;
            }
            navigateToPage(i);
            if (i==0) refreshDashboard();
            if (i==2) refreshScholarships();
            if (i==3) refreshMatches();
            if (i==4) refreshApplications();
            if (i==5) refreshDashboard();
        });
    }
    navigationButtons->button(0)->setChecked(true);
    updateNavigationForRole();
    side->addStretch();
    accountStatus = new QLabel;
    accountStatus->setObjectName("accountStatus");
    side->addWidget(accountStatus);
    auto *userAccount = new QPushButton("Account / Switch user");
    userAccount->setObjectName("navButton");
    userAccount->setCursor(Qt::PointingHandCursor);
    side->addWidget(userAccount);
    connect(userAccount,&QPushButton::clicked,this,[this]() {
        const bool signedIn = openUserAccountDialog();
        refreshUserPages();
        if (adminLoggedIn) {
            navigateToPage(5);
            refreshDashboard();
        } else if (!signedIn) {
            navigateToPage(0);
        }
    });
    auto *exit = new QPushButton("Exit application");
    exit->setObjectName("navButton");
    exit->setCursor(Qt::PointingHandCursor);
    side->addWidget(exit);
    connect(exit, &QPushButton::clicked, qApp, &QApplication::quit);

    auto *content = new QWidget;
    content->setObjectName("content");
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(32,28,32,28);
    contentLayout->setSpacing(20);
    contentLayout->addWidget(pages);

    root->addWidget(sidebar);
    root->addWidget(content,1);

    setStyleSheet(R"(
        QWidget { font-family: "Segoe UI", Arial; font-size: 13px; color: #17243A; }
        QDialog, QMessageBox { background: #FFFFFF; color: #17243A; }
        QDialog QLabel, QMessageBox QLabel { background: transparent; color: #1E293B; }
        QDialogButtonBox QPushButton, QMessageBox QPushButton { background: #EAF0F8; color: #243B5A; border: 0; border-radius: 8px; padding: 9px 16px; font-weight: 600; }
        QDialogButtonBox QPushButton:hover, QMessageBox QPushButton:hover { background: #DCE7F5; }
        QWidget#sidebar { background: #101D32; }
        QLabel#brand { color: white; font-size: 26px; font-weight: 800; padding-left: 7px; }
        QLabel#sideTag { color: #9BAEC8; font-size: 9px; letter-spacing: 1px; padding-left: 8px; }
        QLabel#navSection { color: #8296B2; font-size: 10px; font-weight: 700; letter-spacing: 1px; padding: 5px 12px; }
        QLabel#accountStatus { color: #AFC0D6; background: #192A42; border: 1px solid #263A55; border-radius: 9px; padding: 10px 12px; font-size: 11px; }
        QPushButton#navButton { color: #CED9E8; background: transparent; border: 0; text-align: left; padding: 12px 13px; border-radius: 9px; font-weight: 600; }
        QPushButton#navButton:hover { background: #1D304B; color: white; }
        QPushButton#navButton:checked { background: #243B5B; color: white; border-left: 3px solid #66A6FF; padding-left: 10px; }
        QWidget#content { background: #F4F7FB; }
        QLabel#pageHeading { color: #14243D; font-size: 28px; font-weight: 750; }
        QLabel#muted { color: #64748B; font-size: 13px; }
        QFrame#statCard { background: white; border: 1px solid #E4EAF2; border-top: 3px solid #4F83E8; border-radius: 13px; }
        QGroupBox { background: white; border: 1px solid #E4EAF2; border-radius: 14px; margin-top: 12px; padding: 16px; font-weight: 700; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; color: #334155; }
        QLabel#statValue { font-size: 29px; font-weight: 800; color: #1D4ED8; }
        QPushButton[kind="primary"] { background: #2563EB; color: white; border: 0; border-radius: 8px; padding: 10px 17px; font-weight: 650; }
        QPushButton[kind="primary"]:hover { background: #1D4ED8; }
        QPushButton[kind="primary"]:pressed { background: #1E40AF; }
        QPushButton[kind="secondary"] { background: #EAF0F8; color: #243B5A; border: 0; border-radius: 8px; padding: 10px 15px; font-weight: 600; }
        QPushButton[kind="secondary"]:hover { background: #DCE7F5; }
        QPushButton#accountModeButton { background: #F1F5F9; color: #52647B; border: 1px solid #E1E8F0; border-radius: 8px; padding: 10px 14px; font-weight: 600; }
        QPushButton#accountModeButton:checked { background: #E4EEFF; color: #1D4ED8; border: 1px solid #AFCBFF; }
        QPushButton[kind="danger"] { background: #FDE8E8; color: #991B1B; border: 0; border-radius: 8px; padding: 10px 15px; font-weight: 600; }
        QPushButton[kind="danger"]:hover { background: #FBD5D5; }
        QLineEdit, QComboBox, QDoubleSpinBox, QDateEdit, QTextEdit { background: white; border: 1px solid #CBD5E1; border-radius: 8px; padding: 9px; selection-background-color: #CFE1FF; }
        QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus, QDateEdit:focus, QTextEdit:focus { border: 1px solid #4F8FF7; }
        QComboBox QAbstractItemView { background: #FFFFFF; color: #1E293B; selection-background-color: #DBEAFE; selection-color: #172B4D; }
        QComboBox QAbstractItemView::item:selected { background-color: #2563EB; color: #FFFFFF; }
        QCalendarWidget, QCalendarWidget QWidget, QCalendarWidget QAbstractItemView { background: #FFFFFF; color: #1E293B; }
        QTableWidget { background: white; alternate-background-color: #F7F9FC; border: 1px solid #E4EAF2; border-radius: 10px; selection-background-color: #DCE9FC; selection-color: #172B4D; outline: 0; }
        QTableWidget::item { padding: 8px; border: 0; }
        QTableWidget::item:selected, QTableWidget::item:selected:active { background-color: #2563EB; color: #FFFFFF; }
        QTableWidget::item:selected:!active { background-color: #DCE9FC; color: #172B4D; }
        QHeaderView::section { background: #F0F4F9; color: #41536D; border: 0; padding: 12px 10px; font-weight: 700; }
        QTabWidget::pane { background: white; border: 1px solid #E4EAF2; border-radius: 10px; top: -1px; }
        QTabBar::tab { background: #EAF0F8; color: #52647B; border: 1px solid #E4EAF2; padding: 10px 18px; font-weight: 600; }
        QTabBar::tab:selected { background: white; color: #1D4ED8; border-bottom: 2px solid #2563EB; }
        QToolTip { color: #F8FAFC; background: #17243A; border: 0; padding: 6px 8px; }
    )");
    refreshDashboard();
    if (!store.hasActiveUser()) {
        openUserAccountDialog();
    }
    refreshUserPages();
}

void MainWindow::navigateToPage(int index) {
    pages->setCurrentIndex(index);
    if (navigationButtons && navigationButtons->button(index)) {
        navigationButtons->button(index)->setChecked(true);
    }
}

void MainWindow::updateNavigationForRole() {
    for (int index = 0; index < navigationButtons->buttons().size(); ++index) {
        navigationButtons->button(index)->setVisible(
            adminLoggedIn ? index == 5 : index < 5);
    }
    workspaceSection->setVisible(!adminLoggedIn);
    managementSection->setVisible(adminLoggedIn);
}

void MainWindow::setAdminMode(bool enabled) {
    if (enabled && store.hasActiveUser()) {
        store.logoutUser();
        saveData();
    }

    adminLoggedIn = enabled;
    updateNavigationForRole();
    navigateToPage(enabled ? 5 : 0);
    refreshUserPages();
}

void MainWindow::refreshAccountStatus() {
    if (!accountStatus) {
        return;
    }

    if (adminLoggedIn) {
        accountStatus->setText("ADMINISTRATOR SESSION");
    } else {
        accountStatus->setText(store.hasActiveUser()
            ? QString("SIGNED IN AS\n%1").arg(store.activeUsername())
            : "No student signed in");
    }
}

bool MainWindow::openUserAccountDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle("Account sign in");
    auto *layout = new QVBoxLayout(&dialog);

    auto *title = new QLabel;
    title->setObjectName("pageHeading");
    layout->addWidget(title);
    auto *message = new QLabel;
    message->setObjectName("muted");
    message->setWordWrap(true);
    layout->addWidget(message);

    auto *modeButtons = new QHBoxLayout;
    auto *signInMode = new QPushButton("Sign in");
    auto *createAccountMode = new QPushButton("Create account");
    auto *setupAdminMode = store.hasAdminAccount()
        ? nullptr : new QPushButton("Set up admin");
    signInMode->setObjectName("accountModeButton");
    createAccountMode->setObjectName("accountModeButton");
    signInMode->setCheckable(true);
    createAccountMode->setCheckable(true);
    auto *modeGroup = new QButtonGroup(&dialog);
    modeGroup->setExclusive(true);
    modeGroup->addButton(signInMode);
    modeGroup->addButton(createAccountMode);
    const bool hasExistingAccount = store.hasUsers() || store.hasAdminAccount();
    signInMode->setChecked(hasExistingAccount);
    createAccountMode->setChecked(!hasExistingAccount);
    modeButtons->addWidget(signInMode);
    modeButtons->addWidget(createAccountMode);
    if (setupAdminMode) {
        setupAdminMode->setObjectName("accountModeButton");
        setupAdminMode->setCheckable(true);
        modeGroup->addButton(setupAdminMode);
        modeButtons->addWidget(setupAdminMode);
    }
    layout->addLayout(modeButtons);

    auto *formWidget = new QWidget;
    auto *form = new QFormLayout(formWidget);
    auto *username = new QLineEdit;
    auto *password = new QLineEdit;
    auto *confirmPassword = new QLineEdit;
    password->setEchoMode(QLineEdit::Password);
    confirmPassword->setEchoMode(QLineEdit::Password);
    form->addRow("Username", username);
    form->addRow("Password", password);
    form->addRow("Confirm password", confirmPassword);
    QWidget *confirmPasswordLabel = form->labelForField(confirmPassword);
    layout->addWidget(formWidget);

    auto *errorMessage = new QLabel;
    errorMessage->setStyleSheet("color: #B91C1C;");
    errorMessage->setWordWrap(true);
    layout->addWidget(errorMessage);

    auto *buttons = new QDialogButtonBox;
    QPushButton *submitButton =
        buttons->addButton("Sign in", QDialogButtonBox::AcceptRole);
    submitButton->setDefault(true);
    QPushButton *signOutButton = nullptr;
    if (store.hasActiveUser()) {
        signOutButton =
            buttons->addButton("Sign out", QDialogButtonBox::DestructiveRole);
    }
    buttons->addButton(QDialogButtonBox::Cancel);
    layout->addWidget(buttons);

    const auto updateMode = [title, message, confirmPassword, confirmPasswordLabel,
                             submitButton, errorMessage, signInMode,
                             createAccountMode, setupAdminMode]() {
        const bool creatingStudent = createAccountMode->isChecked();
        const bool settingUpAdmin =
            setupAdminMode && setupAdminMode->isChecked();
        const bool creatingAccount = creatingStudent || settingUpAdmin;
        title->setText(settingUpAdmin ? "Set up administrator account"
            : creatingStudent ? "Create your account" : "Welcome back");
        message->setText(settingUpAdmin
            ? "Create the administrator account used to manage scholarship listings."
            : creatingStudent
                ? "Create an account to save your profile and application tracker on this computer."
                : "Sign in to continue. Administrator credentials open the Admin Dashboard.");
        confirmPassword->setVisible(creatingAccount);
        if (confirmPasswordLabel) {
            confirmPasswordLabel->setVisible(creatingAccount);
        }
        submitButton->setText(settingUpAdmin ? "Set up admin"
            : creatingStudent ? "Create account" : "Sign in");
        errorMessage->clear();
        signInMode->setProperty("active", signInMode->isChecked());
        createAccountMode->setProperty("active", creatingStudent);
    };
    connect(signInMode, &QPushButton::clicked, &dialog, updateMode);
    connect(createAccountMode, &QPushButton::clicked, &dialog, updateMode);
    if (setupAdminMode) {
        connect(setupAdminMode, &QPushButton::clicked, &dialog, updateMode);
    }
    updateMode();

    connect(submitButton, &QPushButton::clicked, this,
            [this, &dialog, username, password, confirmPassword,
             signInMode, createAccountMode, setupAdminMode, errorMessage]() {
        if (signInMode->isChecked()) {
            const QString cleanUsername = username->text().trimmed();
            if (store.verifyAdminLogin(cleanUsername, password->text())) {
                setAdminMode(true);
                dialog.accept();
                return;
            }
            if (store.loginUser(cleanUsername, password->text())) {
                setAdminMode(false);
                dialog.accept();
                return;
            }
            errorMessage->setText(store.isUserSuspended(cleanUsername)
                ? "This student account is suspended. Contact the administrator."
                : "Username or password is incorrect.");
            return;
        }

        if (setupAdminMode && setupAdminMode->isChecked()) {
            if (store.hasAdminAccount()) {
                errorMessage->setText("An administrator account already exists.");
                return;
            }
            if (username->text().trimmed().size() < 3 ||
                password->text().size() < 8) {
                errorMessage->setText(
                    "Use a username with at least 3 characters and a password with at least 8 characters.");
                return;
            }
            if (password->text() != confirmPassword->text()) {
                errorMessage->setText("The passwords do not match.");
                return;
            }
            store.setAdminCredentials(username->text().trimmed(),
                                      password->text());
            if (!saveData()) {
                store.clearAdminCredentials();
                return;
            }
            setAdminMode(true);
            dialog.accept();
            return;
        }

        if (password->text() != confirmPassword->text()) {
            errorMessage->setText("The passwords do not match.");
            return;
        }

        QString error;
        if (!store.createUserAccount(username->text(),password->text(),&error)) {
            errorMessage->setText(error);
            return;
        }

        if (!saveData()) {
            store.removeUserAccount(username->text());
            errorMessage->setText("The account could not be saved. Check the save error and try again.");
            return;
        }
        setAdminMode(false);
        dialog.accept();
    });
    if (signOutButton) {
        connect(signOutButton, &QPushButton::clicked, this, [this, &dialog]() {
            store.logoutUser();
            saveData();
            dialog.accept();
        });
    }
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    dialog.setMinimumWidth(440);
    dialog.exec();
    return store.hasActiveUser();
}

bool MainWindow::ensureUserIsSignedIn() {
    if (store.hasActiveUser()) {
        return true;
    }

    if (openUserAccountDialog()) {
        refreshUserPages();
        return true;
    }

    return false;
}

void MainWindow::refreshUserPages() {
    refreshAccountStatus();
    refreshProfileFields();
    refreshDashboard();
    refreshScholarships();
    refreshMatches();
    refreshApplications();
}

void MainWindow::refreshProfileFields() {
    if (!profileNameEdit) {
        return;
    }

    profileNameEdit->setText(store.student.name);
    profileNationalityEdit->setText(store.student.nationality);
    profileDegreeEdit->setCurrentText(store.student.degreeLevel);
    profileFieldEdit->setText(store.student.field);
    profileCountryEdit->setCurrentText(store.student.preferredCountry);
    profileGpaEdit->setValue(store.student.gpa);
}

QWidget *MainWindow::makeDashboard() {
    auto *page = new QWidget;
    auto *l = new QVBoxLayout(page); l->setSpacing(16);
    l->addWidget(heading("Dashboard"));
    auto *sub = new QLabel("Your scholarship discovery and application workspace.");
    sub->setObjectName("muted"); l->addWidget(sub);

    auto *grid = new QGridLayout;
    grid->setSpacing(12);
    grid->setContentsMargins(0, 0, 0, 0);
    const QStringList titles = {"Scholarships listed","Eligible matches","Applications tracked","Fully funded options"};
    for (int i=0;i<4;++i) {
        auto *card = new QFrame; card->setObjectName("statCard");
        auto *v = new QVBoxLayout(card); v->setContentsMargins(16,14,16,14);
        auto *t = new QLabel(titles[i]); t->setObjectName("muted");
        auto *n = new QLabel("0"); n->setObjectName("statValue");
        dashboardValueLabels.push_back(n);
        v->addWidget(t); v->addWidget(n);
        grid->addWidget(card, 0, i);
    }
    l->addLayout(grid);
    auto *box = new QGroupBox("Scholarships recommended by your field");
    auto *bl = new QVBoxLayout(box);
    auto *message = new QLabel("Scholarships with a similar study field are shown first. Select a row and open its official application page.");
    message->setObjectName("muted"); bl->addWidget(message);
    l->addWidget(box);
    dashboardScholarshipTable = new QTableWidget(0,4);
    dashboardScholarshipTable->setHorizontalHeaderLabels({"Scholarship","Provider","Deadline","Funding"});
    styleTable(dashboardScholarshipTable);
    l->addWidget(dashboardScholarshipTable,1);
    auto *openApplication = actionButton("Open selected application page");
    l->addWidget(openApplication,0,Qt::AlignLeft);
    connect(openApplication,&QPushButton::clicked,this,[this]() {
        openSelectedApplicationUrl(dashboardScholarshipTable);
    });
    auto *tip = new QLabel(
        "Complete My Profile, then browse scholarships and track applications.");
    tip->setObjectName("muted");
    l->addWidget(tip);
    return page;
}

QWidget *MainWindow::makeProfilePage() {
    auto *page = new QWidget; auto *l = new QVBoxLayout(page); l->setSpacing(14);
    l->addWidget(heading("My Profile"));
    auto *sub = new QLabel(
        "Scholarships are matched to the next study level and your field. Other shows all levels.");
    sub->setObjectName("muted"); l->addWidget(sub);
    auto *form = new QGroupBox("Student information"); auto *f = new QFormLayout(form);
    profileNameEdit = new QLineEdit(store.student.name);
    profileNationalityEdit = new QLineEdit(store.student.nationality);
    profileDegreeEdit = new QComboBox;
    profileDegreeEdit->addItems({"High School","Bachelors","Masters","PhD","Other"});
    profileDegreeEdit->setCurrentText(store.student.degreeLevel);
    profileFieldEdit = new QLineEdit(store.student.field);
    profileCountryEdit = new QComboBox;
    profileCountryEdit->addItems({"Any","Germany","United Kingdom","United States","Canada","Australia","Europe","Other"});
    profileCountryEdit->setCurrentText(store.student.preferredCountry);
    profileGpaEdit = new QDoubleSpinBox;
    profileGpaEdit->setRange(0,4);
    profileGpaEdit->setSingleStep(0.05);
    profileGpaEdit->setDecimals(2);
    profileGpaEdit->setValue(store.student.gpa);
    f->addRow("Full name",profileNameEdit);
    f->addRow("Nationality",profileNationalityEdit);
    f->addRow("Current study level",profileDegreeEdit);
    f->addRow("Field of study",profileFieldEdit);
    f->addRow("Preferred country",profileCountryEdit);
    f->addRow("GPA (4.0 scale)",profileGpaEdit);
    l->addWidget(form);
    auto *save = actionButton("Save profile");
    l->addWidget(save,0,Qt::AlignLeft); l->addStretch();
    connect(save,&QPushButton::clicked,this,[this]() {
        const StudentProfile previous = store.student;
        store.student.name=profileNameEdit->text().trimmed();
        store.student.nationality=profileNationalityEdit->text().trimmed();
        store.student.degreeLevel=profileDegreeEdit->currentText();
        store.student.field=profileFieldEdit->text().trimmed();
        store.student.preferredCountry=profileCountryEdit->currentText();
        store.student.gpa=profileGpaEdit->value();
        store.updateActiveUserProfile();
        if (!saveData()) {
            store.student = previous;
            store.updateActiveUserProfile();
            return;
        }
        refreshUserPages();
        QMessageBox::information(this,"Profile saved","Your profile has been saved on this computer.");
    });
    return page;
}

QWidget *MainWindow::makeScholarshipPage() {
    auto *page = new QWidget; auto *l = new QVBoxLayout(page); l->setSpacing(13);
    l->addWidget(heading("Find Scholarships"));
    auto *sub = new QLabel("Search scholarships matching your next study level and field.");
    sub->setObjectName("muted"); l->addWidget(sub);
    auto *search = new QLineEdit;
    search->setClearButtonEnabled(true);
    search->setPlaceholderText("Search by name, provider, country, field or funding...");
    l->addWidget(search);
    scholarshipTable = new QTableWidget(0,6);
    scholarshipTable->setHorizontalHeaderLabels({"Scholarship","Provider","Country","Degree","Funding","Deadline"});
    styleTable(scholarshipTable); l->addWidget(scholarshipTable);
    auto *buttons = new QHBoxLayout;
    auto *sort = actionButton("Sort by deadline","secondary");
    auto *apply = actionButton("Track selected application");
    auto *openApplication = actionButton("Open application page","secondary");
    buttons->addWidget(sort); buttons->addStretch(); buttons->addWidget(openApplication); buttons->addWidget(apply);
    l->addLayout(buttons);
    connect(search,&QLineEdit::textChanged,this,&MainWindow::refreshScholarships);
    connect(sort,&QPushButton::clicked,this,[this]() {
        store.scholarships = DSA::sortByDeadline(store.scholarships);
        refreshScholarships();
    });
    connect(apply,&QPushButton::clicked,this,&MainWindow::addSelectedToApplications);
    connect(openApplication,&QPushButton::clicked,this,[this]() {
        openSelectedApplicationUrl(scholarshipTable);
    });
    connect(scholarshipTable,&QTableWidget::cellDoubleClicked,this,
            [this](int row,int) { showScholarshipDetails(row); });
    refreshScholarships();
    return page;
}

QWidget *MainWindow::makeEligibilityPage() {
    auto *page = new QWidget; auto *l = new QVBoxLayout(page); l->setSpacing(13);
    l->addWidget(heading("Eligibility Checker"));
    auto *sub = new QLabel("Rule-based screening using the profile and criteria currently recorded.");
    sub->setObjectName("muted"); l->addWidget(sub);
    auto *run = actionButton("Check my eligibility");
    l->addWidget(run,0,Qt::AlignLeft);
    matchTable = new QTableWidget(0,4);
    matchTable->setHorizontalHeaderLabels({"Scholarship","Result","Relevance","Reason / details"});
    styleTable(matchTable); l->addWidget(matchTable);
    matchTable->setWordWrap(true);
    matchTable->setTextElideMode(Qt::ElideNone);
    matchTable->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Interactive);
    matchTable->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Interactive);
    matchTable->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Interactive);
    matchTable->horizontalHeader()->setSectionResizeMode(3,QHeaderView::Stretch);
    matchTable->setColumnWidth(0,250);
    matchTable->setColumnWidth(1,175);
    matchTable->setColumnWidth(2,100);
    matchTable->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    connect(run,&QPushButton::clicked,this,&MainWindow::refreshMatches);
    refreshMatches();
    return page;
}

QWidget *MainWindow::makeApplicationsPage() {
    auto *page = new QWidget; auto *l = new QVBoxLayout(page); l->setSpacing(13);
    l->addWidget(heading("My Applications"));
    auto *sub = new QLabel("Track progress. Actual applications are submitted on each provider's official portal.");
    sub->setObjectName("muted"); l->addWidget(sub);
    applicationTable = new QTableWidget(0,2);
    applicationTable->setHorizontalHeaderLabels({"Scholarship","Status"});
    styleTable(applicationTable); l->addWidget(applicationTable);
    auto *row = new QHBoxLayout;
    auto *status = new QComboBox; status->addItems({"Preparing","In progress","Submitted","Interview","Awarded","Rejected"});
    auto *update = actionButton("Update selected status");
    auto *remove = actionButton("Remove selected","danger");
    row->addWidget(status); row->addWidget(update); row->addWidget(remove); row->addStretch();
    l->addLayout(row);
    connect(update,&QPushButton::clicked,this,[this,status]() {
        int r=applicationTable->currentRow();
        if(r<0 || r>=store.applicationCount()) { QMessageBox::warning(this,"Select application","Choose an application row first."); return; }
        const Application previousApplication = store.applicationAt(r);
        if (!store.setApplicationStatus(r,status->currentText())) return;
        if (!saveData()) {
            store.setApplicationStatus(r,previousApplication.status);
            return;
        }
        refreshApplications(); refreshDashboard();
    });
    connect(remove,&QPushButton::clicked,this,[this]() {
        int r=applicationTable->currentRow();
        if(r<0 || r>=store.applicationCount()) { QMessageBox::warning(this,"Select application","Choose an application row first."); return; }
        Application removed;
        if (!store.removeApplicationAt(r,&removed)) return;
        if (!saveData()) {
            store.insertApplicationAt(r,removed);
            return;
        }
        refreshApplications(); refreshDashboard();
    });
    refreshApplications();
    return page;
}

QWidget *MainWindow::makeManagePage() {
    auto *page = new QWidget; auto *l = new QVBoxLayout(page); l->setSpacing(13);
    l->addWidget(heading("Admin Dashboard"));
    auto *sub = new QLabel(
        "Manage scholarship listings and student accounts. Passwords are never displayed.");
    sub->setObjectName("muted"); l->addWidget(sub);
    adminStats = new QLabel;
    adminStats->setObjectName("muted");
    l->addWidget(adminStats);

    auto *tabs = new QTabWidget;
    auto *scholarshipPage = new QWidget;
    auto *scholarshipLayout = new QVBoxLayout(scholarshipPage);
    manageTable = new QTableWidget(0,6);
    manageTable->setObjectName("manageTable");
    manageTable->setHorizontalHeaderLabels({"ID","Scholarship","Provider","Country","Degree","Deadline"});
    styleTable(manageTable);
    scholarshipLayout->addWidget(manageTable, 1);
    auto *buttons = new QHBoxLayout;
    auto *add = actionButton("Add scholarship");
    auto *edit = actionButton("Edit selected","secondary");
    auto *del = actionButton("Delete selected","danger");
    auto *viewData = actionButton("View saved data","secondary");
    auto *logout = actionButton("Log out","secondary");
    buttons->addWidget(add); buttons->addWidget(edit); buttons->addWidget(del); buttons->addStretch();
    buttons->addWidget(viewData);
    buttons->addWidget(logout);
    scholarshipLayout->addLayout(buttons);
    tabs->addTab(scholarshipPage, "Scholarships");

    auto *usersPage = new QWidget;
    auto *usersLayout = new QVBoxLayout(usersPage);
    userStats = new QLabel;
    userStats->setObjectName("muted");
    usersLayout->addWidget(userStats);
    userTable = new QTableWidget(0, 8);
    userTable->setHorizontalHeaderLabels(
        {"Username", "Name", "Nationality", "Degree", "Field",
         "Preferred country", "GPA", "Status"});
    styleTable(userTable);
    userTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    userTable->horizontalHeader()->setStretchLastSection(true);
    usersLayout->addWidget(userTable, 1);
    auto *userActions = new QHBoxLayout;
    auto *resetPassword = actionButton("Reset password", "secondary");
    auto *suspendUser = actionButton("Suspend / restore", "secondary");
    auto *deleteUser = actionButton("Delete account", "danger");
    userActions->addWidget(resetPassword);
    userActions->addWidget(suspendUser);
    userActions->addWidget(deleteUser);
    userActions->addStretch();
    usersLayout->addLayout(userActions);
    tabs->addTab(usersPage, "Users");

    l->addWidget(tabs, 1);
    connect(add,&QPushButton::clicked,this,[this]() { addScholarshipDialog(); });
    connect(edit,&QPushButton::clicked,this,&MainWindow::editSelectedScholarship);
    connect(del,&QPushButton::clicked,this,&MainWindow::deleteSelectedScholarship);
    connect(viewData, &QPushButton::clicked, this, [this]() {
        if (!adminLoggedIn) {
            QMessageBox::warning(this, "Admin access required",
                                 "Sign in to the Admin Dashboard to view saved data.");
            return;
        }
        if (!QDesktopServices::openUrl(
                QUrl::fromLocalFile(store.dataFilePath()))) {
            QMessageBox::warning(this, "Could not open data",
                                 "The saved data file could not be opened.");
        }
    });
    connect(logout,&QPushButton::clicked,this,[this]() {
        setAdminMode(false);
    });
    connect(resetPassword, &QPushButton::clicked,
            this, &MainWindow::resetSelectedUserPassword);
    connect(suspendUser, &QPushButton::clicked,
            this, &MainWindow::toggleSelectedUserSuspension);
    connect(deleteUser, &QPushButton::clicked,
            this, &MainWindow::deleteSelectedUser);
    return page;
}

void MainWindow::refreshUsers() {
    if (!userTable) {
        return;
    }
    if (!adminLoggedIn) {
        userTable->setRowCount(0);
        if (userStats) userStats->clear();
        return;
    }

    const QVector<UserSummary> users = store.userSummaries();
    userTable->setRowCount(0);
    for (const UserSummary &user : users) {
        const int row = userTable->rowCount();
        userTable->insertRow(row);
        setCell(userTable, row, 0, user.username);
        setCell(userTable, row, 1,
                user.profile.name.isEmpty() ? "Not provided" : user.profile.name);
        setCell(userTable, row, 2,
                user.profile.nationality.isEmpty()
                    ? "Not provided" : user.profile.nationality);
        setCell(userTable, row, 3, user.profile.degreeLevel);
        setCell(userTable, row, 4,
                user.profile.field.isEmpty() ? "Not provided" : user.profile.field);
        setCell(userTable, row, 5, user.profile.preferredCountry);
        setCell(userTable, row, 6, QString::number(user.profile.gpa, 'f', 2));
        setCell(userTable, row, 7, user.suspended ? "Suspended" : "Active");
    }

    if (userStats) {
        userStats->setText(
            QString("%1 registered student accounts").arg(users.size()));
    }
}

void MainWindow::reloadDataAfterSaveFailure() {
    QString error;
    if (!store.load(&error)) {
        QMessageBox::critical(this, "Reload error",
                              "Could not reload saved data:\n" + error);
    }
    refreshUserPages();
}

void MainWindow::resetSelectedUserPassword() {
    const int row = userTable->currentRow();
    if (row < 0 || !userTable->item(row, 0)) {
        QMessageBox::warning(this, "Select a user",
                             "Choose a student account first.");
        return;
    }

    const QString username = userTable->item(row, 0)->text();
    QDialog dialog(this);
    dialog.setWindowTitle("Reset student password");
    QFormLayout form(&dialog);
    QLineEdit newPassword;
    QLineEdit confirmPassword;
    newPassword.setEchoMode(QLineEdit::Password);
    confirmPassword.setEchoMode(QLineEdit::Password);
    form.addRow("New password (8+ characters)", &newPassword);
    form.addRow("Confirm new password", &confirmPassword);
    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    form.addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    if (newPassword.text() != confirmPassword.text()) {
        QMessageBox::warning(this, "Passwords do not match",
                             "Enter the same password in both fields.");
        return;
    }

    QString error;
    if (!store.resetUserPassword(username, newPassword.text(), &error)) {
        QMessageBox::warning(this, "Could not reset password", error);
        return;
    }
    if (!saveData()) {
        reloadDataAfterSaveFailure();
        return;
    }

    QMessageBox::information(this, "Password reset",
                             "The password was reset. Share it with the student securely.");
}

void MainWindow::toggleSelectedUserSuspension() {
    const int row = userTable->currentRow();
    if (row < 0 || !userTable->item(row, 0) || !userTable->item(row, 7)) {
        QMessageBox::warning(this, "Select a user",
                             "Choose a student account first.");
        return;
    }

    const QString username = userTable->item(row, 0)->text();
    const bool suspendAccount = userTable->item(row, 7)->text() == "Active";
    if (!store.setUserSuspended(username, suspendAccount)) {
        QMessageBox::warning(this, "Account unavailable",
                             "The student account could not be found.");
        return;
    }
    if (!saveData()) {
        reloadDataAfterSaveFailure();
        return;
    }
    refreshDashboard();
}

void MainWindow::deleteSelectedUser() {
    const int row = userTable->currentRow();
    if (row < 0 || !userTable->item(row, 0)) {
        QMessageBox::warning(this, "Select a user",
                             "Choose a student account first.");
        return;
    }

    const QString username = userTable->item(row, 0)->text();
    const auto answer = QMessageBox::question(
        this, "Delete student account",
        QString("Delete %1 and its profile and tracked applications? This cannot be undone.")
            .arg(username),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    if (!store.removeUserAccount(username)) {
        QMessageBox::warning(this, "Account unavailable",
                             "The student account could not be found.");
        return;
    }
    if (!saveData()) {
        reloadDataAfterSaveFailure();
        return;
    }
    refreshDashboard();
}

void MainWindow::refreshScholarships(const QString &keyword) {
    if(!scholarshipTable) return;
    scholarshipTable->setRowCount(0);
    if (!store.hasActiveUser()) return;
    const QVector<Scholarship> studentScholarships =
        DSA::filterForStudent(store.student, store.scholarships);
    const auto found = DSA::search(studentScholarships, keyword);
    for(const auto &s:found) {
        int r=scholarshipTable->rowCount(); scholarshipTable->insertRow(r);
        setCell(scholarshipTable,r,0,s.name); setCell(scholarshipTable,r,1,s.provider);
        setCell(scholarshipTable,r,2,s.country); setCell(scholarshipTable,r,3,s.degreeLevel);
        setCell(scholarshipTable,r,4,s.funding); setCell(scholarshipTable,r,5,s.deadline);
        scholarshipTable->item(r,0)->setData(Qt::UserRole,s.id);
    }
}

void MainWindow::showScholarshipDetails(int row) {
    if (!scholarshipTable || row < 0 || !scholarshipTable->item(row,0)) {
        return;
    }

    const int scholarshipId =
        scholarshipTable->item(row,0)->data(Qt::UserRole).toInt();
    for (const Scholarship &scholarship : store.scholarships) {
        if (scholarship.id != scholarshipId) {
            continue;
        }

        QDialog dialog(this);
        dialog.setWindowTitle("Scholarship details");
        auto *layout = new QVBoxLayout(&dialog);
        auto *form = new QFormLayout;
        layout->addLayout(form);

        const auto addValue = [form](const QString &labelText,
                                     const QString &valueText) {
            auto *value = new QLabel(valueText.isEmpty() ? "Not provided" : valueText);
            value->setWordWrap(true);
            value->setTextInteractionFlags(Qt::TextSelectableByMouse);
            form->addRow(labelText,value);
        };

        addValue("Scholarship ID",QString::number(scholarship.id));
        addValue("Name",scholarship.name);
        addValue("Provider",scholarship.provider);
        addValue("Country",scholarship.country);
        addValue("Degree level",scholarship.degreeLevel);
        addValue("Field of study",scholarship.field);
        addValue("Eligible nationality",scholarship.nationality);
        addValue("Minimum GPA (4.0 scale)",QString::number(scholarship.minimumGpa,'f',2));
        addValue("Funding",scholarship.funding);
        addValue("Deadline",scholarship.deadline);
        addValue("Application URL",scholarship.applicationUrl);

        auto *description = new QTextEdit;
        description->setReadOnly(true);
        description->setPlainText(
            scholarship.description.isEmpty() ? "Not provided" : scholarship.description);
        description->setMinimumHeight(110);
        form->addRow("Description",description);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
        layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::accept);
        dialog.resize(720,580);
        dialog.exec();
        return;
    }
}

void MainWindow::refreshMatches() {
    if(!matchTable) return;
    matchTable->setRowCount(0);
    if (!store.hasActiveUser()) return;
    const QVector<Scholarship> studentScholarships =
        DSA::filterForStudent(store.student,store.scholarships);
    const auto results=DSA::match(store.student,studentScholarships);
    for(const auto &m:results) {
        int r=matchTable->rowCount(); matchTable->insertRow(r);
        setCell(matchTable,r,0,m.scholarshipName); setCell(matchTable,r,1,m.status);
        setCell(matchTable,r,2,QString::number(m.relevanceScore)+"%");
        setCell(matchTable,r,3,m.reasons.join(" "));
        matchTable->item(r,3)->setTextAlignment(Qt::AlignLeft|Qt::AlignTop);
    }
    matchTable->resizeRowsToContents();
}
void MainWindow::refreshApplications() {
    if(!applicationTable) return;
    applicationTable->setRowCount(0);
    for(int applicationIndex=0;applicationIndex<store.applicationCount();++applicationIndex) {
        const Application a = store.applicationAt(applicationIndex);
        int r=applicationTable->rowCount(); applicationTable->insertRow(r);
        setCell(applicationTable,r,0,a.scholarshipName);
        setCell(applicationTable,r,1,a.status);
    }
}
void MainWindow::refreshDashboard() {
    const QVector<Scholarship> studentScholarships = store.hasActiveUser()
        ? DSA::filterForStudent(store.student,store.scholarships)
        : QVector<Scholarship>();
    int eligibleCount = 0;
    for (const auto &match : DSA::match(store.student,studentScholarships)) {
        if (match.status == "Eligible (criteria match)") ++eligibleCount;
    }
    int fundedCount = 0;
    for (const auto &scholarship : studentScholarships) {
        if (scholarship.funding.contains("fully",Qt::CaseInsensitive)) ++fundedCount;
    }
    if (dashboardValueLabels.size() == 4) {
        dashboardValueLabels[0]->setText(QString::number(studentScholarships.size()));
        dashboardValueLabels[1]->setText(QString::number(eligibleCount));
        dashboardValueLabels[2]->setText(QString::number(store.applicationCount()));
        dashboardValueLabels[3]->setText(QString::number(fundedCount));
    }
    if (dashboardScholarshipTable) {
        const QVector<Scholarship> deadlineSorted = DSA::sortByDeadline(studentScholarships);
        const QVector<int> relatedIds =
            DSA::relatedScholarshipsByField(studentScholarships, store.student.field);
        QVector<Scholarship> dashboardScholarships;
        for (int relatedId : relatedIds) {
            for (const Scholarship &scholarship : deadlineSorted) {
                if (scholarship.id == relatedId) {
                    dashboardScholarships.push_back(scholarship);
                    break;
                }
            }
        }

        for (const Scholarship &scholarship : deadlineSorted) {
            if (!relatedIds.contains(scholarship.id)) {
                dashboardScholarships.push_back(scholarship);
            }
        }

        dashboardScholarshipTable->setRowCount(0);
        const int rowCount = qMin(8,dashboardScholarships.size());
        for (int i = 0; i < rowCount; ++i) {
            const Scholarship &scholarship = dashboardScholarships[i];
            const int row = dashboardScholarshipTable->rowCount();
            dashboardScholarshipTable->insertRow(row);
            setCell(dashboardScholarshipTable,row,0,scholarship.name);
            setCell(dashboardScholarshipTable,row,1,scholarship.provider);
            setCell(dashboardScholarshipTable,row,2,scholarship.deadline);
            setCell(dashboardScholarshipTable,row,3,scholarship.funding);
            dashboardScholarshipTable->item(row,0)->setData(Qt::UserRole,scholarship.id);
        }
    }
    if (manageTable) {
        manageTable->setRowCount(0);
        for (const auto &scholarship : store.scholarships) {
            const int row = manageTable->rowCount();
            manageTable->insertRow(row);
            setCell(manageTable,row,0,QString::number(scholarship.id));
            setCell(manageTable,row,1,scholarship.name);
            setCell(manageTable,row,2,scholarship.provider);
            setCell(manageTable,row,3,scholarship.country);
            setCell(manageTable,row,4,scholarship.degreeLevel);
            setCell(manageTable,row,5,scholarship.deadline);
        }
    }
    if (adminStats) {
        adminStats->setText(
            QString("%1 scholarship listings | %2 registered student accounts")
                .arg(store.scholarships.size())
                .arg(store.userSummaries().size()));
    }
    refreshUsers();
}
bool MainWindow::saveData() {
    QString error;
    if(!store.save(&error)) {
        QMessageBox::critical(this,"Save error","Could not save data:\n"+error);
        return false;
    }
    return true;
}
void MainWindow::openSelectedApplicationUrl(QTableWidget *table) {
    const int row = table->currentRow();
    if (row < 0 || !table->item(row,0)) {
        QMessageBox::warning(this,"Select scholarship","Choose a scholarship row first.");
        return;
    }
    const int scholarshipId = table->item(row,0)->data(Qt::UserRole).toInt();
    for (const auto &scholarship : store.scholarships) {
        if (scholarship.id != scholarshipId) continue;
        const QUrl url(scholarship.applicationUrl,QUrl::StrictMode);
        if (!url.isValid() || (url.scheme() != "https" && url.scheme() != "http") ||
            url.host().isEmpty()) {
            QMessageBox::warning(this,"Application link unavailable",
                                 "This scholarship does not have a valid application URL yet.");
            return;
        }
        if (!QDesktopServices::openUrl(url)) {
            QMessageBox::warning(this,"Could not open link",
                                 "Your computer could not open the application page.");
        }
        return;
    }
    QMessageBox::warning(this,"Scholarship unavailable","This scholarship could not be found.");
}
void MainWindow::addSelectedToApplications() {
    int row=scholarshipTable->currentRow();
    if(row<0) { QMessageBox::warning(this,"Select scholarship","Choose a scholarship row first."); return; }
    int id=scholarshipTable->item(row,0)->data(Qt::UserRole).toInt();
    for (int applicationIndex = 0;
         applicationIndex < store.applicationCount();
         applicationIndex++) {
        const Application application = store.applicationAt(applicationIndex);
        if (application.scholarshipId == id) {
            QMessageBox::information(this,"Already tracked","This scholarship is already in your application tracker.");
            return;
        }
    }
    QString name=scholarshipTable->item(row,0)->text();
    store.addApplication({id, name, "Preparing", "", ""});
    if (!saveData()) {
        Application removed;
        store.removeApplicationAt(store.applicationCount() - 1,&removed);
        return;
    }
    refreshApplications(); refreshDashboard();
    QMessageBox::information(this,"Added","Scholarship added to My Applications.");
}
void MainWindow::addScholarshipDialog() {
    if (!adminLoggedIn) {
        QMessageBox::warning(this,"Admin sign in required","Sign in to the Admin Dashboard before adding scholarships.");
        return;
    }
    Scholarship scholarship;
    if (!scholarshipForm(this,scholarship,&scholarship,"Add scholarship")) return;
    scholarship.id = store.nextScholarshipId();
    store.scholarships.push_back(scholarship);
    if (!saveData()) {
        store.scholarships.removeLast();
        return;
    }
    refreshDashboard();
    refreshScholarships();
}
void MainWindow::editSelectedScholarship() {
    if (!adminLoggedIn) return;
    const int row = manageTable->currentRow();
    if (row < 0 || !manageTable->item(row,0)) {
        QMessageBox::warning(this,"Select record","Choose a scholarship first.");
        return;
    }
    bool ok = false;
    const int id = manageTable->item(row,0)->text().toInt(&ok);
    if (!ok) return;
    for (int index = 0; index < store.scholarships.size(); ++index) {
        if (store.scholarships[index].id != id) continue;
        Scholarship updated;
        if (!scholarshipForm(this,store.scholarships[index],&updated,"Edit scholarship")) return;
        const Scholarship previous = store.scholarships[index];
        store.scholarships[index] = updated;
        if (!saveData()) {
            store.scholarships[index] = previous;
            return;
        }
        refreshDashboard();
        refreshScholarships();
        return;
    }
}
void MainWindow::deleteSelectedScholarship() {
    if (!adminLoggedIn) return;
    const int row = manageTable->currentRow();
    if (row < 0 || !manageTable->item(row,0)) {
        QMessageBox::warning(this,"Select record","Choose a scholarship first.");
        return;
    }
    const int id = manageTable->item(row,0)->text().toInt();
    const auto answer = QMessageBox::question(this,"Delete scholarship",
                                               "Delete this scholarship record?");
    if (answer != QMessageBox::Yes) return;
    for (int index = 0; index < store.scholarships.size(); ++index) {
        if (store.scholarships[index].id != id) continue;
        const Scholarship removed = store.scholarships.takeAt(index);
        if (!saveData()) {
            store.scholarships.insert(index,removed);
            return;
        }
        refreshDashboard();
        refreshScholarships();
        return;
    }
}
