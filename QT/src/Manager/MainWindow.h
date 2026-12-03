
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QStackedWidget;
class LoginPage;
class ManagerHomePage;
class AuthManager;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QStackedWidget *pageStack;

    LoginPage *loginPage;
    ManagerHomePage *homePage;

    AuthManager *authManager;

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
