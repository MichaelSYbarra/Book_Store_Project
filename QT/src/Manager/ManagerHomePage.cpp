
#include "ManagerHomePage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QMessageBox>
#include <QAbstractItemView>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QVariant>


ManagerHomePage::ManagerHomePage(
    const QString &managerName,
    const QString &token,
    QWidget *parent
)
    : QWidget(parent)
{
    accessToken = token;
    apiBaseUrl = "http://localhost:5000/api/v1";

    networkManager = new QNetworkAccessManager(this);

    // ========================================================
    // MAIN LAYOUT
    // ========================================================

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // ========================================================
    // HEADER
    // ========================================================

    QHBoxLayout *headerLayout = new QHBoxLayout();

    QLabel *titleLabel = new QLabel("Book Store");
    titleLabel->setStyleSheet(
        "font-size: 22px; font-weight: bold;"
    );

    welcomeLabel = new QLabel(
        "Welcome, " + managerName
    );

    booksButton = new QPushButton("Books");
    ordersButton = new QPushButton("Orders");
    logoutButton = new QPushButton("Logout");

    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(welcomeLabel);
    headerLayout->addSpacing(15);
    headerLayout->addWidget(booksButton);
    headerLayout->addWidget(ordersButton);
    headerLayout->addWidget(logoutButton);

    mainLayout->addLayout(headerLayout);

    // ========================================================
    // CONTENT STACK
    // ========================================================

    contentStack = new QStackedWidget();

    mainLayout->addWidget(contentStack);

    // ========================================================
    // BOOKS PAGE
    // ========================================================

    QWidget *booksPage = new QWidget();
    QVBoxLayout *booksLayout = new QVBoxLayout(booksPage);

    QLabel *booksTitle = new QLabel("Manage Books");
    booksTitle->setStyleSheet(
        "font-size: 18px; font-weight: bold;"
    );

    booksLayout->addWidget(booksTitle);

    // Book entry fields
    QGridLayout *bookForm = new QGridLayout();

    titleInput = new QLineEdit();
    authorInput = new QLineEdit();
    priceInput = new QLineEdit();
    copiesInput = new QLineEdit();

    titleInput->setPlaceholderText("Book title");
    authorInput->setPlaceholderText("Book author");
    priceInput->setPlaceholderText("Price");
    copiesInput->setPlaceholderText("Available copies");

    bookForm->addWidget(new QLabel("Title:"), 0, 0);
    bookForm->addWidget(titleInput, 0, 1);

    bookForm->addWidget(new QLabel("Author:"), 0, 2);
    bookForm->addWidget(authorInput, 0, 3);

    bookForm->addWidget(new QLabel("Price:"), 1, 0);
    bookForm->addWidget(priceInput, 1, 1);

    bookForm->addWidget(new QLabel("Available Copies:"), 1, 2);
    bookForm->addWidget(copiesInput, 1, 3);

    booksLayout->addLayout(bookForm);

    // Book action buttons
    QHBoxLayout *bookButtonLayout = new QHBoxLayout();

    addBookButton = new QPushButton("Add Book");
    updateCopiesButton = new QPushButton("Update Selected Quantity");
    refreshBooksButton = new QPushButton("Refresh Books");

    bookButtonLayout->addWidget(addBookButton);
    bookButtonLayout->addWidget(updateCopiesButton);
    bookButtonLayout->addStretch();
    bookButtonLayout->addWidget(refreshBooksButton);

    booksLayout->addLayout(bookButtonLayout);

    // Book table
    booksTable = new QTableWidget();

    booksTable->setColumnCount(5);
    booksTable->setHorizontalHeaderLabels({
        "Title",
        "Author",
        "Price",
        "Available Copies",
        "Book ID"
    });

    booksTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    booksTable->setColumnHidden(4, true);

    booksTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    booksTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    booksTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    booksLayout->addWidget(booksTable);

    booksStatusLabel = new QLabel("Ready.");
    booksLayout->addWidget(booksStatusLabel);

    contentStack->addWidget(booksPage);

    // ========================================================
    // ORDERS PAGE
    // ========================================================

    QWidget *ordersPage = new QWidget();
    QVBoxLayout *ordersLayout = new QVBoxLayout(ordersPage);

    QLabel *ordersTitle = new QLabel("Manage Orders");
    ordersTitle->setStyleSheet(
        "font-size: 18px; font-weight: bold;"
    );

    ordersLayout->addWidget(ordersTitle);

    // Order filters and buttons
    QHBoxLayout *orderControls = new QHBoxLayout();

    orderStatusFilter = new QComboBox();

    orderStatusFilter->addItem("All Orders", "");
    orderStatusFilter->addItem("Pending", "PENDING");
    orderStatusFilter->addItem("Paid", "PAID");

    refreshOrdersButton = new QPushButton("Refresh Orders");
    viewOrderButton = new QPushButton("View Details");
    markPaidButton = new QPushButton("Mark as Paid");

    markPaidButton->setEnabled(false);
    viewOrderButton->setEnabled(false);

    orderControls->addWidget(new QLabel("Status:"));
    orderControls->addWidget(orderStatusFilter);
    orderControls->addStretch();
    orderControls->addWidget(viewOrderButton);
    orderControls->addWidget(markPaidButton);
    orderControls->addWidget(refreshOrdersButton);

    ordersLayout->addLayout(orderControls);

    // Orders table
    ordersTable = new QTableWidget();

    ordersTable->setColumnCount(6);

    ordersTable->setHorizontalHeaderLabels({
        "Order ID",
        "Customer ID",
        "Created",
        "Total",
        "Status",
        "Updated"
    });

    ordersTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    ordersTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    ordersTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    ordersTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    ordersLayout->addWidget(ordersTable);

    ordersStatusLabel = new QLabel("Ready.");
    ordersLayout->addWidget(ordersStatusLabel);

    contentStack->addWidget(ordersPage);

    // ========================================================
    // NAVIGATION CONNECTIONS
    // ========================================================

    connect(
        booksButton,
        &QPushButton::clicked,
        this,
        &ManagerHomePage::showBooksPage
    );

    connect(
        ordersButton,
        &QPushButton::clicked,
        this,
        &ManagerHomePage::showOrdersPage
    );

    // ========================================================
    // BOOK CONNECTIONS
    // ========================================================

    connect(
        refreshBooksButton,
        &QPushButton::clicked,
        this,
        &ManagerHomePage::loadBooks
    );

    connect(
        addBookButton,
        &QPushButton::clicked,
        this,
        &ManagerHomePage::addBook
    );

    connect(
        updateCopiesButton,
        &QPushButton::clicked,
        this,
        &ManagerHomePage::updateBookCopies
    );

    // ========================================================
    // ORDER CONNECTIONS
    // ========================================================

    connect(
        refreshOrdersButton,
        &QPushButton::clicked,
        this,
        &ManagerHomePage::loadOrders
    );

    connect(
        orderStatusFilter,
        &QComboBox::currentIndexChanged,
        this,
        [this](int) {
            loadOrders();
        }
    );

    connect(
        viewOrderButton,
        &QPushButton::clicked,
        this,
        &ManagerHomePage::viewSelectedOrder
    );

    connect(
        markPaidButton,
        &QPushButton::clicked,
        this,
        &ManagerHomePage::markSelectedOrderPaid
    );

    connect(
        ordersTable,
        &QTableWidget::itemSelectionChanged,
        this,
        [this]() {

            bool selected = ordersTable->currentRow() >= 0;

            viewOrderButton->setEnabled(selected);

            bool pending = false;

            if (selected) {
                QTableWidgetItem *statusItem =
                    ordersTable->item(
                        ordersTable->currentRow(),
                        4
                    );

                pending = statusItem &&
                    statusItem->text() == "PENDING";
            }

            markPaidButton->setEnabled(pending);
        }
    );

    // ========================================================
    // LOGOUT
    // ========================================================

    connect(
        logoutButton,
        &QPushButton::clicked,
        this,
        [this]() {

            QMessageBox::StandardButton answer =
                QMessageBox::question(
                    this,
                    "Logout",
                    "Are you sure you want to log out?",
                    QMessageBox::Yes | QMessageBox::No
                );

            if (answer == QMessageBox::Yes) {
                logoutButton->setEnabled(false);
                emit logoutRequested();
            }
        }
    );

    // Initial page
    contentStack->setCurrentIndex(0);

    // Load initial books
    loadBooks();
}


// ============================================================
// LOGOUT
// ============================================================

void ManagerHomePage::enableLogoutButton()
{
    logoutButton->setEnabled(true);
}


// ============================================================
// NAVIGATION
// ============================================================

void ManagerHomePage::showBooksPage()
{
    contentStack->setCurrentIndex(0);
    loadBooks();
}

void ManagerHomePage::showOrdersPage()
{
    contentStack->setCurrentIndex(1);
    loadOrders();
}


// ============================================================
// SHARED ERROR HANDLING
// ============================================================

QString ManagerHomePage::getErrorMessage(
    const QByteArray &responseData,
    const QString &fallback
) const
{
    QJsonParseError parseError;

    QJsonDocument document =
        QJsonDocument::fromJson(responseData, &parseError);

    if (parseError.error == QJsonParseError::NoError &&
        document.isObject()) {

        QJsonObject object = document.object();

        QString message = object["error"].toString();

        if (message.isEmpty()) {
            message = object["message"].toString();
        }

        if (!message.isEmpty()) {
            return message;
        }
    }

    return fallback;
}


// ============================================================
// BOOK SELECTION
// ============================================================

QString ManagerHomePage::selectedBookId() const
{
    int row = booksTable->currentRow();

    if (row < 0) {
        return "";
    }

    QTableWidgetItem *item = booksTable->item(row, 4);

    if (!item) {
        return "";
    }

    return item->text();
}


// ============================================================
// ORDER SELECTION
// ============================================================

QString ManagerHomePage::selectedOrderId() const
{
    int row = ordersTable->currentRow();

    if (row < 0) {
        return "";
    }

    QTableWidgetItem *item = ordersTable->item(row, 0);

    if (!item) {
        return "";
    }

    return item->text();
}


// ============================================================
// LOAD BOOKS
// ============================================================

void ManagerHomePage::loadBooks()
{
    booksStatusLabel->setText("Loading books...");
    refreshBooksButton->setEnabled(false);

    QUrl url(apiBaseUrl + "/books?limit=100");

    QNetworkRequest request(url);

    request.setRawHeader(
        "Authorization",
        ("Bearer " + accessToken).toUtf8()
    );

    QNetworkReply *reply = networkManager->get(request);

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]() {

            QByteArray responseData = reply->readAll();

            int statusCode =
                reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute
                ).toInt();

            refreshBooksButton->setEnabled(true);

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200) {

                booksStatusLabel->setText(
                    getErrorMessage(
                        responseData,
                        reply->errorString()
                    )
                );

                reply->deleteLater();
                return;
            }

            QJsonParseError parseError;

            QJsonDocument document =
                QJsonDocument::fromJson(
                    responseData,
                    &parseError
                );

            if (parseError.error != QJsonParseError::NoError ||
                !document.isArray()) {

                booksStatusLabel->setText(
                    "Invalid response from server."
                );

                reply->deleteLater();
                return;
            }

            QJsonArray books = document.array();

            booksTable->setRowCount(0);

            for (const QJsonValue &value : books) {

                QJsonObject book = value.toObject();

                int row = booksTable->rowCount();

                booksTable->insertRow(row);

                booksTable->setItem(
                    row, 0,
                    new QTableWidgetItem(
                        book["title"].toString()
                    )
                );

                booksTable->setItem(
                    row, 1,
                    new QTableWidgetItem(
                        book["author"].toString()
                    )
                );

                double price =
                    book["price"].toVariant().toDouble();

                booksTable->setItem(
                    row, 2,
                    new QTableWidgetItem(
                        QString("$%1").arg(price, 0, 'f', 2)
                    )
                );

                booksTable->setItem(
                    row, 3,
                    new QTableWidgetItem(
                        QString::number(
                            book["available_copies"].toInt()
                        )
                    )
                );

                // Store ID in hidden column
                booksTable->setItem(
                    row, 4,
                    new QTableWidgetItem(
                        book["id"].toString(
                            book["_id"].toString()
                        )
                    )
                );
            }

            booksStatusLabel->setText(
                QString("Loaded %1 book(s).").arg(books.size())
            );

            reply->deleteLater();
        }
    );
}


// ============================================================
// ADD BOOK
// ============================================================

void ManagerHomePage::addBook()
{
    QString title = titleInput->text().trimmed();
    QString author = authorInput->text().trimmed();

    bool priceValid = false;
    bool copiesValid = false;

    double price = priceInput->text().toDouble(&priceValid);
    int copies = copiesInput->text().toInt(&copiesValid);

    if (title.isEmpty() || author.isEmpty()) {
        QMessageBox::warning(
            this,
            "Invalid Input",
            "Please enter a book title and author."
        );
        return;
    }

    if (!priceValid || price < 0) {
        QMessageBox::warning(
            this,
            "Invalid Price",
            "Please enter a valid non-negative price."
        );
        return;
    }

    if (!copiesValid || copies < 0) {
        QMessageBox::warning(
            this,
            "Invalid Inventory",
            "Please enter a valid non-negative quantity."
        );
        return;
    }

    QJsonObject book;

    book["title"] = title;
    book["author"] = author;
    book["price"] = price;
    book["available_copies"] = copies;

    QNetworkRequest request(
        QUrl(apiBaseUrl + "/books")
    );

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        "application/json"
    );

    request.setRawHeader(
        "Authorization",
        ("Bearer " + accessToken).toUtf8()
    );

    addBookButton->setEnabled(false);

    QNetworkReply *reply = networkManager->post(
        request,
        QJsonDocument(book).toJson()
    );

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]() {

            QByteArray responseData = reply->readAll();

            int statusCode =
                reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute
                ).toInt();

            addBookButton->setEnabled(true);

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 201) {

                QMessageBox::warning(
                    this,
                    "Add Book Failed",
                    getErrorMessage(
                        responseData,
                        reply->errorString()
                    )
                );

                reply->deleteLater();
                return;
            }

            QMessageBox::information(
                this,
                "Book Added",
                "The book was added successfully."
            );

            titleInput->clear();
            authorInput->clear();
            priceInput->clear();
            copiesInput->clear();

            loadBooks();

            reply->deleteLater();
        }
    );
}


// ============================================================
// UPDATE BOOK INVENTORY
// ============================================================

void ManagerHomePage::updateBookCopies()
{
    QString bookId = selectedBookId();

    if (bookId.isEmpty()) {
        QMessageBox::warning(
            this,
            "No Book Selected",
            "Please select a book first."
        );
        return;
    }

    bool valid = false;

    int copies = copiesInput->text().toInt(&valid);

    if (!valid || copies < 0) {
        QMessageBox::warning(
            this,
            "Invalid Inventory",
            "Enter a valid non-negative quantity in Available Copies."
        );
        return;
    }

    QJsonObject updates;
    updates["available_copies"] = copies;

    QNetworkRequest request(
        QUrl(apiBaseUrl + "/books/" + bookId)
    );

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        "application/json"
    );

    request.setRawHeader(
        "Authorization",
        ("Bearer " + accessToken).toUtf8()
    );

    updateCopiesButton->setEnabled(false);

    QNetworkReply *reply = networkManager->put(
        request,
        QJsonDocument(updates).toJson()
    );

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]() {

            QByteArray responseData = reply->readAll();

            int statusCode =
                reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute
                ).toInt();

            updateCopiesButton->setEnabled(true);

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200) {

                QMessageBox::warning(
                    this,
                    "Inventory Update Failed",
                    getErrorMessage(
                        responseData,
                        reply->errorString()
                    )
                );

                reply->deleteLater();
                return;
            }

            QMessageBox::information(
                this,
                "Inventory Updated",
                "Book quantity updated successfully."
            );

            copiesInput->clear();

            loadBooks();

            reply->deleteLater();
        }
    );
}


// ============================================================
// LOAD ORDERS
// ============================================================

void ManagerHomePage::loadOrders()
{
    ordersStatusLabel->setText("Loading orders...");
    refreshOrdersButton->setEnabled(false);

    QString status =
        orderStatusFilter->currentData().toString();

    QString endpoint =
        apiBaseUrl + "/manager/orders?limit=100&offset=0";

    if (!status.isEmpty()) {
        endpoint += "&status=" + status;
    }

    QNetworkRequest request{QUrl(endpoint)};

    request.setRawHeader(
        "Authorization",
        ("Bearer " + accessToken).toUtf8()
    );

    QNetworkReply *reply = networkManager->get(request);

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]() {

            QByteArray responseData = reply->readAll();

            int statusCode =
                reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute
                ).toInt();

            refreshOrdersButton->setEnabled(true);

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200) {

                ordersStatusLabel->setText(
                    getErrorMessage(
                        responseData,
                        reply->errorString()
                    )
                );

                reply->deleteLater();
                return;
            }

            QJsonParseError parseError;

            QJsonDocument document =
                QJsonDocument::fromJson(
                    responseData,
                    &parseError
                );

            if (parseError.error != QJsonParseError::NoError ||
                !document.isArray()) {

                ordersStatusLabel->setText(
                    "Invalid response from server."
                );

                reply->deleteLater();
                return;
            }

            QJsonArray orders = document.array();

            ordersTable->setRowCount(0);

            for (const QJsonValue &value : orders) {

                QJsonObject order = value.toObject();

                int row = ordersTable->rowCount();

                ordersTable->insertRow(row);

                ordersTable->setItem(
                    row, 0,
                    new QTableWidgetItem(
                        QString::number(order["id"].toVariant().toLongLong())
                    )
                );

                ordersTable->setItem(
                    row, 1,
                    new QTableWidgetItem(
                        QString::number(
                            order["customer_id"].toVariant().toLongLong()
                        )
                    )
                );

                ordersTable->setItem(
                    row, 2,
                    new QTableWidgetItem(
                        order["created_at"].toString()
                    )
                );

                double total =
                    order["total_price"].toVariant().toDouble();

                ordersTable->setItem(
                    row, 3,
                    new QTableWidgetItem(
                        QString("$%1").arg(total, 0, 'f', 2)
                    )
                );

                ordersTable->setItem(
                    row, 4,
                    new QTableWidgetItem(
                        order["status"].toString()
                    )
                );

                ordersTable->setItem(
                    row, 5,
                    new QTableWidgetItem(
                        order["updated_at"].toString()
                    )
                );
            }

            ordersStatusLabel->setText(
                QString("Loaded %1 order(s).").arg(orders.size())
            );

            markPaidButton->setEnabled(false);
            viewOrderButton->setEnabled(false);

            reply->deleteLater();
        }
    );
}


// ============================================================
// VIEW ORDER DETAILS
// ============================================================

void ManagerHomePage::viewSelectedOrder()
{
    QString orderId = selectedOrderId();

    if (orderId.isEmpty()) {
        QMessageBox::warning(
            this,
            "No Order Selected",
            "Please select an order first."
        );
        return;
    }

    QNetworkRequest request(
        QUrl(apiBaseUrl + "/manager/orders/" + orderId)
    );

    request.setRawHeader(
        "Authorization",
        ("Bearer " + accessToken).toUtf8()
    );

    viewOrderButton->setEnabled(false);

    QNetworkReply *reply = networkManager->get(request);

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]() {

            QByteArray responseData = reply->readAll();

            int statusCode =
                reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute
                ).toInt();

            viewOrderButton->setEnabled(
                ordersTable->currentRow() >= 0
            );

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200) {

                QMessageBox::warning(
                    this,
                    "Order Lookup Failed",
                    getErrorMessage(
                        responseData,
                        reply->errorString()
                    )
                );

                reply->deleteLater();
                return;
            }

            QJsonParseError parseError;

            QJsonDocument document =
                QJsonDocument::fromJson(
                    responseData,
                    &parseError
                );

            if (parseError.error != QJsonParseError::NoError ||
                !document.isObject()) {

                QMessageBox::warning(
                    this,
                    "Invalid Response",
                    "Could not read the order details."
                );

                reply->deleteLater();
                return;
            }

            QJsonObject order = document.object();

            QString details;

            details += "Order ID: " +
                QString::number(order["id"].toVariant().toLongLong());

            details += "\nCustomer ID: " +
                QString::number(order["customer_id"].toVariant().toLongLong());

            details += "\nStatus: " +
                order["status"].toString();

            details += "\n\nBooks:\n";

            QJsonArray items = order["items"].toArray();

            for (const QJsonValue &value : items) {

                QJsonObject item = value.toObject();

                QString title = item["book_title"].toString();

                int quantity = item["quantity"].toInt();

                double unitPrice =
                    item["unit_price"].toVariant().toDouble();

                double lineTotal =
                    item["line_total"].toVariant().toDouble();

                details += QString(
                    "\n%1\n  Quantity: %2"
                    "\n  Unit Price: $%3"
                    "\n  Line Total: $%4\n"
                ).arg(title)
                 .arg(quantity)
                 .arg(unitPrice, 0, 'f', 2)
                 .arg(lineTotal, 0, 'f', 2);
            }

            double total =
                order["total_price"].toVariant().toDouble();

            details += QString(
                "\nOrder Total: $%1"
            ).arg(total, 0, 'f', 2);

            QMessageBox::information(
                this,
                "Order Details",
                details
            );

            reply->deleteLater();
        }
    );
}


// ============================================================
// MARK ORDER AS PAID
// ============================================================

void ManagerHomePage::markSelectedOrderPaid()
{
    QString orderId = selectedOrderId();

    if (orderId.isEmpty()) {
        return;
    }

    QMessageBox::StandardButton answer =
        QMessageBox::question(
            this,
            "Confirm Payment",
            "Mark order #" + orderId + " as PAID?",
            QMessageBox::Yes | QMessageBox::No
        );

    if (answer != QMessageBox::Yes) {
        return;
    }

    QJsonObject update;
    update["status"] = "PAID";

    QNetworkRequest request(
        QUrl(
            apiBaseUrl +
            "/manager/orders/" +
            orderId +
            "/status"
        )
    );

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        "application/json"
    );

    request.setRawHeader(
        "Authorization",
        ("Bearer " + accessToken).toUtf8()
    );

    markPaidButton->setEnabled(false);

    QNetworkReply *reply = networkManager->sendCustomRequest(
        request,
        "PATCH",
        QJsonDocument(update).toJson()
    );

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]() {

            QByteArray responseData = reply->readAll();

            int statusCode =
                reply->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute
                ).toInt();

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200) {

                QMessageBox::warning(
                    this,
                    "Payment Update Failed",
                    getErrorMessage(
                        responseData,
                        reply->errorString()
                    )
                );

                reply->deleteLater();
                loadOrders();
                return;
            }

            QMessageBox::information(
                this,
                "Payment Updated",
                "The order has been marked as PAID."
            );

            reply->deleteLater();

            loadOrders();
        }
    );
}
