
#ifndef CUSTOMERHOMEPAGE_H
#define CUSTOMERHOMEPAGE_H

#include <QWidget>
#include <QString>

class QLabel;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QNetworkAccessManager;

class CustomerHomePage : public QWidget
{
    Q_OBJECT

public:
    explicit CustomerHomePage(
        const QString &customerName,
        const QString &accessToken,
        QWidget *parent = nullptr
    );

private:
    QLabel *welcomeLabel;
    QLabel *booksStatusLabel;

    QPushButton *booksButton;
    QPushButton *orderButton;
    QPushButton *refreshButton;

    QStackedWidget *contentStack;
    QTableWidget *booksTable;

    QNetworkAccessManager *networkManager;

    QString accessToken;
    QString apiBaseUrl;

    void loadBooks();

private slots:
    void showBooksPage();
    void showOrderPage();
};

#endif
