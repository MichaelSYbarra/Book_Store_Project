
#include "MainWindow.h"

#include "pages/LoginPage.h"
#include "pages/CustomerHomePage.h"

#include <QStackedWidget>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Book Store - Customer");
    resize(900, 600);

    // Create authentication manager
    authManager = new AuthManager(this);

    // Initialize dashboard pointer
    homePage = nullptr;

    // Create page container
    pageStack = new QStackedWidget(this);
    setCentralWidget(pageStack);

    // Create login page
    loginPage = new LoginPage(this);
    pageStack->addWidget(loginPage);

    // Connect login and registration requests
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

            QString name =
                authManager->getUser()["name"].toString();

            // Remove any previous dashboard
            if (homePage != nullptr) {
                pageStack->removeWidget(homePage);
                delete homePage;
                homePage = nullptr;
            }

            // Create customer dashboard
            homePage = new CustomerHomePage(
                name,
                authManager->getToken(),
                this
            );

            pageStack->addWidget(homePage);

            // Connect logout request
            connect(
                homePage,
                &CustomerHomePage::logoutRequested,
                authManager,
                &AuthManager::logout
            );

            // Switch from login to dashboard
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

                // Remove dashboard from page stack
                pageStack->removeWidget(homePage);

                // Delete dashboard
                delete homePage;
                homePage = nullptr;
            }

            // Return to login screen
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

            // Re-enable logout button so user can retry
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
