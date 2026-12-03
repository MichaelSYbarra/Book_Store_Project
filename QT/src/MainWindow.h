
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

#include "auth/AuthManager.h"

class QStackedWidget;
class LoginPage;
class CustomerHomePage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QStackedWidget *pageStack;

    LoginPage *loginPage;
    CustomerHomePage *homePage = nullptr;

    AuthManager *authManager;

private slots:
    void handleLogin(
        const QString &username,
        const QString &password
    );

    void handleRegistration(
        const QString &username,
        const QString &password,
        const QString &name
    );
};

#endif
