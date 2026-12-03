
#include "LoginPage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
{
    // Main background
    setStyleSheet(
        "LoginPage { background-color: #bdbdbd; }"
    );

    // Main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    mainLayout->setContentsMargins(40, 40, 40, 40);

    // White login panel
    QWidget *loginPanel = new QWidget(this);

    loginPanel->setStyleSheet(
        "background-color: white;"
        "border: 1px solid #888888;"
    );

    loginPanel->setMaximumWidth(400);

    QVBoxLayout *panelLayout = new QVBoxLayout(loginPanel);

    panelLayout->setContentsMargins(30, 30, 30, 30);
    panelLayout->setSpacing(15);

    // Title
    QLabel *title = new QLabel("Book Store Login");

    title->setAlignment(Qt::AlignCenter);

    title->setStyleSheet(
        "font-size: 20px;"
        "font-weight: bold;"
        "border: none;"
    );

    // Username
    usernameInput = new QLineEdit();
    usernameInput->setPlaceholderText("Username");

    // Password
    passwordInput = new QLineEdit();
    passwordInput->setPlaceholderText("Password");
    passwordInput->setEchoMode(QLineEdit::Password);

    // Name
    nameInput = new QLineEdit();
    nameInput->setPlaceholderText("Full Name");

    // Buttons
    loginButton = new QPushButton("Login");
    registerButton = new QPushButton("Register");


    // Add widgets
    panelLayout->addWidget(title);
    panelLayout->addWidget(nameInput);
    panelLayout->addWidget(usernameInput);
    panelLayout->addWidget(passwordInput);
    panelLayout->addWidget(loginButton);
    panelLayout->addWidget(registerButton);

    // Center panel
    mainLayout->addStretch();
    mainLayout->addWidget(loginPanel, 0, Qt::AlignHCenter);
    mainLayout->addStretch();

    // Button signals
    connect(loginButton, &QPushButton::clicked,
            this, [this]() {
        emit loginRequested(
            usernameInput->text(),
            passwordInput->text()
        );
    });

    connect(registerButton, &QPushButton::clicked,
            this, [this]() {
        emit registerRequested(
            usernameInput->text(),
            passwordInput->text(),
            nameInput->text()
        );
    });
}
