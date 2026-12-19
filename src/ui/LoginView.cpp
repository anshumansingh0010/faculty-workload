#include "LoginView.h"
#include "db/UserRepository.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

LoginView::LoginView(QWidget *parent) : QWidget(parent) {
    setStyleSheet("LoginView { background-color: #F0F0F0; }");

    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(24, 24, 24, 24);
    outerLayout->addStretch();

    auto *centerRow = new QHBoxLayout();
    centerRow->addStretch();

    auto *panel = new QFrame();
    panel->setFixedWidth(400);
    panel->setStyleSheet(
        "QFrame { background-color: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 4px; }"
    );
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(28, 26, 28, 24);
    panelLayout->setSpacing(10);

    auto *appTag = new QLabel("ACADEMIC ERP");
    appTag->setStyleSheet("color: #2563EB; font-size: 11px; font-weight: 700; letter-spacing: 0.8px; border: none;");

    auto *title = new QLabel("Faculty Workload & Timetable System");
    title->setStyleSheet("font-size: 16px; font-weight: 700; color: #1E293B; border: none;");

    auto *subtitle = new QLabel("Sign in with your institutional account");
    subtitle->setStyleSheet("font-size: 12px; color: #475569; border: none;");

    auto *form = new QFormLayout();
    form->setSpacing(8);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    usernameEdit = new QLineEdit();
    usernameEdit->setPlaceholderText("e.g., admin, hod_cs, ananya");

    passwordEdit = new QLineEdit();
    passwordEdit->setPlaceholderText("Enter password");
    passwordEdit->setEchoMode(QLineEdit::Password);

    auto *userLbl = new QLabel("Username:");
    userLbl->setStyleSheet("border: none; font-weight: 600; font-size: 12px;");
    auto *passLbl = new QLabel("Password:");
    passLbl->setStyleSheet("border: none; font-weight: 600; font-size: 12px;");

    form->addRow(userLbl, usernameEdit);
    form->addRow(passLbl, passwordEdit);

    showPasswordCheck = new QCheckBox("Show password");
    showPasswordCheck->setStyleSheet("color: #475569; font-size: 12px; border: none;");

    errorLabel = new QLabel();
    errorLabel->setStyleSheet("color: #B91C1C; font-size: 12px; font-weight: 600; border: none;");
    errorLabel->setWordWrap(true);
    errorLabel->hide();

    auto *signInBtn = new QPushButton("Sign In");
    signInBtn->setProperty("class", "PrimaryBtn");
    signInBtn->setMinimumHeight(32);
    signInBtn->setCursor(Qt::PointingHandCursor);

    panelLayout->addWidget(appTag);
    panelLayout->addWidget(title);
    panelLayout->addWidget(subtitle);
    panelLayout->addSpacing(8);
    panelLayout->addLayout(form);
    panelLayout->addWidget(showPasswordCheck);
    panelLayout->addWidget(errorLabel);
    panelLayout->addSpacing(4);
    panelLayout->addWidget(signInBtn);

#ifdef ENABLE_DEMO_BUTTONS
    auto *divider = new QFrame();
    divider->setFrameShape(QFrame::HLine);
    divider->setStyleSheet("background-color: #E2E8F0; border: none; max-height: 1px;");

    auto *demoHeader = new QLabel("Quick-Fill Demo Role:");
    demoHeader->setStyleSheet("color: #475569; font-size: 11px; border: none;");

    auto *demoRow = new QHBoxLayout();
    demoRow->setSpacing(6);

    auto *adminBtn = new QPushButton("Admin");
    adminBtn->setProperty("class", "SecondaryBtn");
    adminBtn->setCursor(Qt::PointingHandCursor);

    auto *hodBtn = new QPushButton("HOD");
    hodBtn->setProperty("class", "SecondaryBtn");
    hodBtn->setCursor(Qt::PointingHandCursor);

    auto *facBtn = new QPushButton("Faculty");
    facBtn->setProperty("class", "SecondaryBtn");
    facBtn->setCursor(Qt::PointingHandCursor);

    demoRow->addWidget(adminBtn);
    demoRow->addWidget(hodBtn);
    demoRow->addWidget(facBtn);

    panelLayout->addSpacing(4);
    panelLayout->addWidget(divider);
    panelLayout->addWidget(demoHeader);
    panelLayout->addLayout(demoRow);

    connect(adminBtn, &QPushButton::clicked, this, &LoginView::fillAdminDemo);
    connect(hodBtn, &QPushButton::clicked, this, &LoginView::fillHodDemo);
    connect(facBtn, &QPushButton::clicked, this, &LoginView::fillFacultyDemo);
#endif

    centerRow->addWidget(panel);
    centerRow->addStretch();
    outerLayout->addLayout(centerRow);
    outerLayout->addStretch();

    connect(showPasswordCheck, &QCheckBox::toggled, this, [this](bool checked) {
        passwordEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(signInBtn, &QPushButton::clicked, this, &LoginView::handleLogin);
    connect(passwordEdit, &QLineEdit::returnPressed, this, &LoginView::handleLogin);
    connect(usernameEdit, &QLineEdit::returnPressed, this, [this]() { passwordEdit->setFocus(); });
}

void LoginView::resetForm() {
    passwordEdit->clear();
    errorLabel->hide();
    usernameEdit->setFocus();
}

void LoginView::fillAdminDemo() {
    usernameEdit->setText("admin");
    passwordEdit->setText("admin123");
    errorLabel->hide();
}

void LoginView::fillHodDemo() {
    usernameEdit->setText("hod_cs");
    passwordEdit->setText("hod123");
    errorLabel->hide();
}

void LoginView::fillFacultyDemo() {
    usernameEdit->setText("ananya");
    passwordEdit->setText("fac123");
    errorLabel->hide();
}

void LoginView::handleLogin() {
    const QString user = usernameEdit->text().trimmed();
    const QString pass = passwordEdit->text();

    if (user.isEmpty() || pass.isEmpty()) {
        errorLabel->setText("Please enter both username and password.");
        errorLabel->show();
        return;
    }

    UserAccount authenticatedUser;
    QString err;
    if (UserRepository::authenticateUser(user, pass, authenticatedUser, err)) {
        errorLabel->hide();
        emit authenticated(authenticatedUser);
    } else {
        errorLabel->setText(err.isEmpty() ? "Invalid username or password." : err);
        errorLabel->show();
        passwordEdit->clear();
        passwordEdit->setFocus();
    }
}
