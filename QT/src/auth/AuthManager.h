
#ifndef AUTHMANAGER_H
#define AUTHMANAGER_H

#include <QObject>
#include <QString>
#include <QJsonObject>

class QNetworkAccessManager;

class AuthManager : public QObject
{
    Q_OBJECT

public:
    explicit AuthManager(QObject *parent = nullptr);

    void login(const QString &username, const QString &password);
    void logout();

    void registerUser(
        const QString &username,
        const QString &password,
        const QString &name
    );

    QString getToken() const;
    QJsonObject getUser() const;

    bool isAuthenticated() const;

signals:
    void loginSucceeded();
    void loginFailed(const QString &message);

    void registrationSucceeded();
    void registrationFailed(const QString &message);

    void logoutSucceeded();
    void logoutFailed(const QString &message);

private:
    QNetworkAccessManager *networkManager;

    QString accessToken;
    QJsonObject currentUser;

    QString baseUrl;
};

#endif
