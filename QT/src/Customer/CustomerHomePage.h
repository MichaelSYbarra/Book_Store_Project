
#ifndef CUSTOMERHOMEPAGE_H
#define CUSTOMERHOMEPAGE_H

#include <QWidget>
#include <QString>

class QLabel;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QNetworkAccessManager;
class QSpinBox;
class QLineEdit;

class CustomerHomePage : public QWidget
{
    Q_OBJECT

public:
    explicit CustomerHomePage(
        const QString &customerName,
        const QString &accessToken,
        QWidget *parent = nullptr
    );


    void enableLogoutButton();

signals:
    void logoutRequested();

private:
    // Header and navigation
    QLabel *welcomeLabel;
    QPushButton *booksButton;
    QPushButton *orderButton;

    QPushButton *logoutButton;

    QStackedWidget *contentStack;

    // Books page
    QLabel *booksStatusLabel;
    QPushButton *refreshButton;
    QPushButton *addBookButton;
    QTableWidget *booksTable;
    QSpinBox *bookQuantitySpinBox;

    QLineEdit *searchInput;
    QPushButton *searchButton;
    QPushButton *clearSearchButton;

    // Order page
    QTableWidget *cartTable;
    QLabel *cartTotalLabel;
    QPushButton *removeBookButton;
    QPushButton *checkoutButton;
    QLabel *cartStatusLabel;

    // API connection
    QNetworkAccessManager *networkManager;
    QString accessToken;
    QString apiBaseUrl;

    // Book catalog
    void loadBooks();

    // Shopping cart
    void addSelectedBook();
    void removeSelectedBook();
    void updateCartTotal();

    // Checkout and billing
    void finalizeOrder();
    void downloadBill(const QString &orderId);

    // Shared helpers
    void showBooksPage();
    void showOrderPage();

    void searchBooks();

    QString getErrorMessage(
        const QByteArray &responseData,
        const QString &fallback
    ) const;


};

#endif
