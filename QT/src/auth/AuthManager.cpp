
#include "AuthManager.h"

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QVariant>

AuthManager::AuthManager(QObject *parent)
    : QObject(parent)
{
    networkManager = new QNetworkAccessManager(this);

    baseUrl = "http://localhost:8080";
}

void AuthManager::login(
    const QString &username,
    const QString &password
)
{
    QUrl url(baseUrl + "/api/auth/login");

    QNetworkRequest request(url);

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        "application/json"
    );

    QJsonObject body;
    body["username"] = username;
    body["password"] = password;

    QNetworkReply *reply = networkManager->post(
        request,
        QJsonDocument(body).toJson()
    );

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {

        int statusCode = reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute
        ).toInt();

        QJsonDocument document =
            QJsonDocument::fromJson(reply->readAll());

        QJsonObject response = document.object();

        if (reply->error() != QNetworkReply::NoError ||
            statusCode != 200)
        {
            QString message = response["message"].toString();

            if (message.isEmpty()) {
                message = reply->errorString();
            }

            emit loginFailed(message);

            reply->deleteLater();
            return;
        }

        accessToken = response["access_token"].toString();
        currentUser = response["user"].toObject();

        if (accessToken.isEmpty() || currentUser.isEmpty()) {
            accessToken.clear();
            currentUser = QJsonObject();

            emit loginFailed("The server returned an invalid login response.");

            reply->deleteLater();
            return;
        }

        emit loginSucceeded();

        reply->deleteLater();
    });
}

void AuthManager::registerUser(
    const QString &username,
    const QString &password,
    const QString &name
)
{
    QUrl url(baseUrl + "/api/auth/register");

    QNetworkRequest request(url);

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        "application/json"
    );

    QJsonObject body;
    body["username"] = username;
    body["password"] = password;
    body["name"] = name;

    QNetworkReply *reply = networkManager->post(
        request,
        QJsonDocument(body).toJson()
    );

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {

        int statusCode = reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute
        ).toInt();

        QJsonDocument document =
            QJsonDocument::fromJson(reply->readAll());

        QJsonObject response = document.object();

        if (reply->error() != QNetworkReply::NoError ||
            statusCode != 201)
        {
            QString message = response["message"].toString();

            if (message.isEmpty()) {
                message = reply->errorString();
            }

            emit registrationFailed(message);

            reply->deleteLater();
            return;
        }

        emit registrationSucceeded();

        reply->deleteLater();
    });
}

QString AuthManager::getToken() const
{
    return accessToken;
}

QJsonObject AuthManager::getUser() const
{
    return currentUser;
}

bool AuthManager::isAuthenticated() const
{
    return !accessToken.isEmpty();
}

// ==================================================
// LOGOUT
// ==================================================

void AuthManager::logout()
{
    if (accessToken.isEmpty()) {
        emit logoutFailed("No active login session.");
        return;
    }

    QUrl url(baseUrl + "/api/auth/logout");

    QNetworkRequest request(url);

    request.setRawHeader(
        "Authorization",
        QByteArray("Bearer ") + accessToken.toUtf8()
    );

    QNetworkReply *reply = networkManager->post(
        request,
        QByteArray()
    );

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]()
        {
            int statusCode = reply->attribute(
                QNetworkRequest::HttpStatusCodeAttribute
            ).toInt();

            QByteArray responseData = reply->readAll();

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200)
            {
                QJsonDocument document =
                    QJsonDocument::fromJson(responseData);

                QString message =
                    document.object()["message"].toString();

                if (message.isEmpty()) {
                    message = reply->errorString();
                }

                emit logoutFailed(message);

                reply->deleteLater();
                return;
            }

            // Clear local authentication information
            accessToken.clear();
            currentUser = QJsonObject();

            emit logoutSucceeded();

            reply->deleteLater();
        }
    );
}