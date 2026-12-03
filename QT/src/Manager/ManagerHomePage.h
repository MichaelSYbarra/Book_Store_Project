
#ifndef MANAGERHOMEPAGE_H
#define MANAGERHOMEPAGE_H

#include <QWidget>
#include <QString>
#include <QByteArray>

class QLabel;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QLineEdit;
class QComboBox;
class QNetworkAccessManager;

class ManagerHomePage : public QWidget
{
    Q_OBJECT

public:
    explicit ManagerHomePage(
        const QString &managerName,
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
    QPushButton *ordersButton;
    QPushButton *logoutButton;

    QStackedWidget *contentStack;

    // Books page
    QLineEdit *titleInput;
    QLineEdit *authorInput;
    QLineEdit *priceInput;
    QLineEdit *copiesInput;

    QPushButton *addBookButton;
    QPushButton *updateCopiesButton;
    QPushButton *refreshBooksButton;

    QTableWidget *booksTable;
    QLabel *booksStatusLabel;

    // Orders page
    QTableWidget *ordersTable;
    QComboBox *orderStatusFilter;

    QPushButton *refreshOrdersButton;
    QPushButton *viewOrderButton;
    QPushButton *markPaidButton;

    QLabel *ordersStatusLabel;

    // Networking
    QNetworkAccessManager *networkManager;

    QString accessToken;
    QString apiBaseUrl;

    // Navigation
    void showBooksPage();
    void showOrdersPage();

    // Books
    void loadBooks();
    void addBook();
    void updateBookCopies();

    // Orders
    void loadOrders();
    void viewSelectedOrder();
    void markSelectedOrderPaid();

    // Helpers
    QString getErrorMessage(
        const QByteArray &responseData,
        const QString &fallback
    ) const;

    QString selectedBookId() const;
    QString selectedOrderId() const;
};

#endif
