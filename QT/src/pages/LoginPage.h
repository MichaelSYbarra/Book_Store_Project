
#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

class QLineEdit;
class QPushButton;

class LoginPage : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);

signals:
    void loginRequested(
        const QString &username,
        const QString &password
    );

    void registerRequested(
        const QString &username,
        const QString &password,
        const QString &name
    );

private:
    QLineEdit *usernameInput;
    QLineEdit *passwordInput;
    QLineEdit *nameInput;

    QPushButton *loginButton;
    QPushButton *registerButton;
};

#endif
