
#include "MainWindow.h"

#include "auth/AuthManager.h"
#include "pages/LoginPage.h"
#include "ManagerHomePage.h"

#include <QStackedWidget>
#include <QMessageBox>
#include <QJsonObject>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Book Store - Manager");
    resize(900, 600);

    authManager = new AuthManager(this);
    homePage = nullptr;

    pageStack = new QStackedWidget(this);
    setCentralWidget(pageStack);

    loginPage = new LoginPage(this);
    pageStack->addWidget(loginPage);

    // Login and registration requests
    connect(
        loginPage,
        &LoginPage::loginRequested,
        this,
        &MainWindow::handleLogin
    );

    connect(
        loginPage,
        &LoginPage::registerRequested,
        this,
        &MainWindow::handleRegistration
    );

    // Successful login
    connect(
        authManager,
        &AuthManager::loginSucceeded,
        this,
        [this]() {

            QJsonObject user = authManager->getUser();

            QString role = user["role"].toString().toUpper();

            // Only managers can use this application
            if (role != "MANAGER") {
                authManager->logout();

                QMessageBox::warning(
                    this,
                    "Access Denied",
                    "This application is only available to managers."
                );

                return;
            }

            QString name = user["name"].toString();

            // Remove previous dashboard if one exists
            if (homePage != nullptr) {
                pageStack->removeWidget(homePage);
                delete homePage;
                homePage = nullptr;
            }

            // Create manager dashboard
            homePage = new ManagerHomePage(
                name,
                authManager->getToken(),
                this
            );

            pageStack->addWidget(homePage);

            // Connect logout request
            connect(
                homePage,
                &ManagerHomePage::logoutRequested,
                authManager,
                &AuthManager::logout
            );

            pageStack->setCurrentWidget(homePage);
        }
    );

    // Failed login
    connect(
        authManager,
        &AuthManager::loginFailed,
        this,
        [this](const QString &message) {

            QMessageBox::warning(
                this,
                "Login Failed",
                message
            );
        }
    );

    // Successful registration
    connect(
        authManager,
        &AuthManager::registrationSucceeded,
        this,
        [this]() {

            QMessageBox::information(
                this,
                "Registration Successful",
                "Your account has been created successfully!\n"
                "You can now log in."
            );
        }
    );

    // Failed registration
    connect(
        authManager,
        &AuthManager::registrationFailed,
        this,
        [this](const QString &message) {

            QMessageBox::warning(
                this,
                "Registration Failed",
                message
            );
        }
    );

    // Successful logout
    connect(
        authManager,
        &AuthManager::logoutSucceeded,
        this,
        [this]() {

            if (homePage != nullptr) {
                pageStack->removeWidget(homePage);
                delete homePage;
                homePage = nullptr;
            }

            pageStack->setCurrentWidget(loginPage);

            QMessageBox::information(
                this,
                "Logged Out",
                "You have successfully logged out."
            );
        }
    );

    // Failed logout
    connect(
        authManager,
        &AuthManager::logoutFailed,
        this,
        [this](const QString &message) {

            QMessageBox::warning(
                this,
                "Logout Failed",
                message
            );

            if (homePage != nullptr) {
                homePage->enableLogoutButton();
            }
        }
    );
}


// LOGIN

void MainWindow::handleLogin(
    const QString &username,
    const QString &password
)
{
    authManager->login(username, password);
}


// REGISTRATION

void MainWindow::handleRegistration(
    const QString &username,
    const QString &password,
    const QString &name
)
{
    authManager->registerUser(
        username,
        password,
        name
    );
}
