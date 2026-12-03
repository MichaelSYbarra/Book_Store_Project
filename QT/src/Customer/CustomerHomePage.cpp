
#include "CustomerHomePage.h"

#include <QUrlQuery>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QSpinBox>
#include <QMessageBox>
#include <QLineEdit>

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>

#include <QUrl>
#include <QByteArray>

#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QFileInfo>


CustomerHomePage::CustomerHomePage(
    const QString &customerName,
    const QString &token,
    QWidget *parent
)
    : QWidget(parent)
{
    accessToken = token;
    apiBaseUrl = "http://localhost:5000";

    networkManager = new QNetworkAccessManager(this);

    // Main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // ===============================
    // HEADER
    // ===============================

    QHBoxLayout *headerLayout = new QHBoxLayout();

    QLabel *titleLabel = new QLabel("Book Store");
    titleLabel->setStyleSheet(
        "font-size: 22px;"
        "font-weight: bold;"
    );

    welcomeLabel = new QLabel("Welcome, " + customerName);

    logoutButton = new QPushButton("Logout");

    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(welcomeLabel);
    headerLayout->addWidget(logoutButton);

    mainLayout->addLayout(headerLayout);

    // ===============================
    // NAVIGATION
    // ===============================

    QHBoxLayout *navigationLayout = new QHBoxLayout();

    booksButton = new QPushButton("Books");
    orderButton = new QPushButton("My Order");

    navigationLayout->addWidget(booksButton);
    navigationLayout->addWidget(orderButton);

    mainLayout->addLayout(navigationLayout);

    // ===============================
    // CONTENT STACK
    // ===============================

    contentStack = new QStackedWidget();

    // ==================================================
    // BOOKS PAGE
    // ==================================================

    QWidget *booksPage = new QWidget();
    QVBoxLayout *booksLayout = new QVBoxLayout(booksPage);

    QLabel *booksTitle = new QLabel("Book Catalog");
    booksTitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
    );

    // Book search controls
    auto *searchLayout = new QHBoxLayout();

    searchInput = new QLineEdit(this);
    searchInput->setPlaceholderText("Search books by title or author...");

    searchButton = new QPushButton("Search", this);
    clearSearchButton = new QPushButton("Clear", this);

    searchLayout->addWidget(searchInput);
    searchLayout->addWidget(searchButton);
    searchLayout->addWidget(clearSearchButton);

    booksLayout->addLayout(searchLayout);

    refreshButton = new QPushButton("Refresh Books");

    booksStatusLabel = new QLabel("Loading books...");

    booksTable = new QTableWidget();

    booksTable->setColumnCount(5);

    booksTable->setHorizontalHeaderLabels({
        "Title",
        "Author",
        "Price",
        "Available Copies",
        "Book ID"
    });

    // Hide internal book ID
    booksTable->setColumnHidden(4, true);

    booksTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    booksTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    booksTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    booksTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    booksTable->verticalHeader()->setVisible(false);

    // Quantity and add-to-order controls
    QHBoxLayout *addLayout = new QHBoxLayout();

    QLabel *quantityLabel = new QLabel("Quantity:");

    bookQuantitySpinBox = new QSpinBox();
    bookQuantitySpinBox->setMinimum(1);
    bookQuantitySpinBox->setMaximum(100);
    bookQuantitySpinBox->setValue(1);

    addBookButton = new QPushButton("Add to Order");
    addBookButton->setEnabled(false);

    addLayout->addWidget(quantityLabel);
    addLayout->addWidget(bookQuantitySpinBox);
    addLayout->addStretch();
    addLayout->addWidget(addBookButton);

    booksLayout->addWidget(booksTitle);
    booksLayout->addWidget(refreshButton);
    booksLayout->addWidget(booksStatusLabel);
    booksLayout->addWidget(booksTable);
    booksLayout->addLayout(addLayout);

    // Enable adding only when a book is selected
    connect(
        booksTable,
        &QTableWidget::itemSelectionChanged,
        this,
        [this]()
        {
            addBookButton->setEnabled(
                !booksTable->selectionModel()
                    ->selectedRows().isEmpty()
            );

            bookQuantitySpinBox->setValue(1);
        }
    );

    // ==================================================
    // ORDER PAGE
    // ==================================================

    QWidget *orderPage = new QWidget();
    QVBoxLayout *orderLayout = new QVBoxLayout(orderPage);

    QLabel *orderTitle = new QLabel("My Order");

    orderTitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
    );

    cartTable = new QTableWidget();

    // Columns:
    // Title, Author, Unit Price, Quantity, Line Total, Book ID
    cartTable->setColumnCount(6);

    cartTable->setHorizontalHeaderLabels({
        "Title",
        "Author",
        "Unit Price",
        "Quantity",
        "Line Total",
        "Book ID"
    });

    cartTable->setColumnHidden(5, true);

    cartTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    cartTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    cartTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    cartTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    cartTable->verticalHeader()->setVisible(false);

    // Cart total
    cartTotalLabel = new QLabel("Order Total: $0.00");

    cartTotalLabel->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
    );

    // Cart controls
    QHBoxLayout *cartButtonLayout = new QHBoxLayout();

    removeBookButton = new QPushButton("Remove Selected");
    checkoutButton = new QPushButton("Finalize Order");

    // removeBookButton->setEnabled(false);
    checkoutButton->setEnabled(false);

    cartButtonLayout->addWidget(removeBookButton);
    cartButtonLayout->addStretch();
    cartButtonLayout->addWidget(checkoutButton);

    cartStatusLabel = new QLabel("Your cart is empty.");

    orderLayout->addWidget(orderTitle);
    orderLayout->addWidget(cartTable);
    orderLayout->addWidget(cartTotalLabel);
    orderLayout->addLayout(cartButtonLayout);
    orderLayout->addWidget(cartStatusLabel);

    // Enable remove button only when a cart item is selected
    connect(
        cartTable,
        &QTableWidget::itemSelectionChanged,
        this,
        [this]()
        {
            removeBookButton->setEnabled(
                !cartTable->selectionModel()
                    ->selectedRows().isEmpty()
            );
        }
    );

    // ==================================================
    // ADD PAGES
    // ==================================================

    contentStack->addWidget(booksPage);
    contentStack->addWidget(orderPage);

    contentStack->setStyleSheet(
        "QStackedWidget {"
        "background-color: white;"
        "border: 1px solid #aaaaaa;"
        "}"
    );

    mainLayout->addWidget(contentStack);

    // ==================================================
    // CONNECTIONS
    // ==================================================

    connect(searchButton, &QPushButton::clicked,
        this, &CustomerHomePage::searchBooks);

    connect(searchInput, &QLineEdit::returnPressed,
            this, &CustomerHomePage::searchBooks);

    connect(clearSearchButton, &QPushButton::clicked,
            this, [this]() {
                searchInput->clear();
                loadBooks();
            });

    connect(
        booksButton,
        &QPushButton::clicked,
        this,
        &CustomerHomePage::showBooksPage
    );

    connect(
        orderButton,
        &QPushButton::clicked,
        this,
        &CustomerHomePage::showOrderPage
    );

    connect(
        refreshButton,
        &QPushButton::clicked,
        this,
        &CustomerHomePage::loadBooks
    );

    connect(
        addBookButton,
        &QPushButton::clicked,
        this,
        &CustomerHomePage::addSelectedBook
    );

    connect(
        removeBookButton,
        &QPushButton::clicked,
        this,
        &CustomerHomePage::removeSelectedBook
    );

    connect(
        checkoutButton,
        &QPushButton::clicked,
        this,
        &CustomerHomePage::finalizeOrder
    );

    connect(
        logoutButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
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

    // Default page and styling
    contentStack->setCurrentIndex(0);

    setStyleSheet(
        "CustomerHomePage {"
        "background-color: #d6d6d6;"
        "}"
        "QPushButton {"
        "padding: 8px;"
        "}"
    );

    // Retrieve books when dashboard opens
    loadBooks();
}


// ==================================================
// LOAD BOOKS FROM FLASK
// ==================================================

void CustomerHomePage::loadBooks()
{
    booksStatusLabel->setText("Loading books...");
    booksTable->setRowCount(0);

    refreshButton->setEnabled(false);
    addBookButton->setEnabled(false);

    QUrl url(apiBaseUrl + "/api/v1/books?limit=100");

    QNetworkRequest request(url);

    request.setRawHeader(
        "Authorization",
        QByteArray("Bearer ") + accessToken.toUtf8()
    );

    request.setRawHeader("Accept", "application/json");

    QNetworkReply *reply = networkManager->get(request);

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]()
        {
            refreshButton->setEnabled(true);

            int statusCode = reply->attribute(
                QNetworkRequest::HttpStatusCodeAttribute
            ).toInt();

            QByteArray responseData = reply->readAll();

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200)
            {
                booksStatusLabel->setText(
                    "Could not load books: " +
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
                !document.isArray())
            {
                booksStatusLabel->setText(
                    "The server returned invalid book data."
                );

                reply->deleteLater();
                return;
            }

            QJsonArray books = document.array();

            for (const QJsonValue &value : books)
            {
                if (!value.isObject()) {
                    continue;
                }

                QJsonObject book = value.toObject();

                int row = booksTable->rowCount();

                booksTable->insertRow(row);

                QString title =
                    book["title"].toString();

                QString author =
                    book["author"].toString();

                // Support either numeric or string prices
                double priceValue =
                    book["price"].toVariant().toDouble();

                int availableCopies =
                    book["available_copies"].toInt();

                QString bookId =
                    book["_id"].toString();

                booksTable->setItem(
                    row, 0, new QTableWidgetItem(title)
                );

                booksTable->setItem(
                    row, 1, new QTableWidgetItem(author)
                );

                QTableWidgetItem *priceItem =
                    new QTableWidgetItem(
                        QString("$%1").arg(priceValue, 0, 'f', 2)
                    );

                // Store the numeric price for cart calculations
                priceItem->setData(
                    Qt::UserRole,
                    priceValue
                );

                booksTable->setItem(row, 2, priceItem);

                booksTable->setItem(
                    row, 3,
                    new QTableWidgetItem(
                        QString::number(availableCopies)
                    )
                );

                booksTable->setItem(
                    row, 4, new QTableWidgetItem(bookId)
                );
            }

            if (booksTable->rowCount() == 0)
            {
                booksStatusLabel->setText("No books were found.");
            }
            else
            {
                booksStatusLabel->setText(
                    QString("Loaded %1 books.")
                        .arg(booksTable->rowCount())
                );
            }

            reply->deleteLater();
        }
    );
}


// ==================================================
// ADD SELECTED BOOK TO CART
// ==================================================

void CustomerHomePage::addSelectedBook()
{
    int row = booksTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(
            this,
            "No Book Selected",
            "Please select a book first."
        );
        return;
    }

    QString title = booksTable->item(row, 0)->text();
    QString author = booksTable->item(row, 1)->text();

    double price =
        booksTable->item(row, 2)->data(Qt::UserRole).toDouble();

    int availableCopies =
        booksTable->item(row, 3)->text().toInt();

    QString bookId =
        booksTable->item(row, 4)->text();

    int requestedQuantity = bookQuantitySpinBox->value();

    if (bookId.isEmpty()) {
        QMessageBox::warning(
            this,
            "Invalid Book",
            "The selected book does not have a valid ID."
        );
        return;
    }

    if (availableCopies <= 0) {
        QMessageBox::warning(
            this,
            "Out of Stock",
            "This book is currently unavailable."
        );
        return;
    }

    // Check whether the book is already in the cart
    for (int cartRow = 0; cartRow < cartTable->rowCount(); cartRow++)
    {
        if (cartTable->item(cartRow, 5)->text() == bookId)
        {
            QSpinBox *quantityBox =
                qobject_cast<QSpinBox *>(
                    cartTable->cellWidget(cartRow, 3)
                );

            int currentQuantity = quantityBox
                ? quantityBox->value()
                : 0;

            if (currentQuantity + requestedQuantity > availableCopies)
            {
                QMessageBox::warning(
                    this,
                    "Insufficient Inventory",
                    "You cannot add more copies than are available."
                );
                return;
            }

            if (quantityBox) {
                quantityBox->setValue(
                    currentQuantity + requestedQuantity
                );
            }

            cartStatusLabel->setText(
                "Book quantity updated."
            );

            updateCartTotal();
            showOrderPage();
            return;
        }
    }

    if (requestedQuantity > availableCopies)
    {
        QMessageBox::warning(
            this,
            "Insufficient Inventory",
            "The requested quantity exceeds available inventory."
        );
        return;
    }

    // Add a new cart row
    int cartRow = cartTable->rowCount();
    cartTable->insertRow(cartRow);

    cartTable->setItem(
        cartRow, 0, new QTableWidgetItem(title)
    );

    cartTable->setItem(
        cartRow, 1, new QTableWidgetItem(author)
    );

    cartTable->setItem(
        cartRow, 2,
        new QTableWidgetItem(
            QString("$%1").arg(price, 0, 'f', 2)
        )
    );

    // Quantity control
    QSpinBox *quantityBox = new QSpinBox();

    quantityBox->setMinimum(1);
    quantityBox->setMaximum(availableCopies);
    quantityBox->setValue(requestedQuantity);

    cartTable->setCellWidget(
        cartRow, 3, quantityBox
    );

    cartTable->setItem(
        cartRow, 4,
        new QTableWidgetItem(
            QString("$%1").arg(
                price * requestedQuantity,
                0, 'f', 2
            )
        )
    );

    cartTable->setItem(
        cartRow, 5, new QTableWidgetItem(bookId)
    );

    // Store the unit price in the row for calculations
    cartTable->item(cartRow, 2)->setData(
        Qt::UserRole,
        price
    );

    cartTable->item(cartRow, 4)->setData(
        Qt::UserRole,
        price * requestedQuantity
    );

    // Update line total when quantity changes
    connect(
        quantityBox,
        &QSpinBox::valueChanged,
        this,
        [this, quantityBox](int quantity)
        {
            for (int row = 0; row < cartTable->rowCount(); row++)
            {
                if (cartTable->cellWidget(row, 3) == quantityBox)
                {
                    double price =
                        cartTable->item(row, 2)
                            ->data(Qt::UserRole).toDouble();

                    double lineTotal = price * quantity;

                    cartTable->item(row, 4)->setText(
                        QString("$%1").arg(
                            lineTotal, 0, 'f', 2
                        )
                    );

                    cartTable->item(row, 4)->setData(
                        Qt::UserRole,
                        lineTotal
                    );

                    break;
                }
            }

            updateCartTotal();
        }
    );

    cartStatusLabel->setText("Book added to your order.");

    updateCartTotal();
    showOrderPage();
}


// ==================================================
// REMOVE SELECTED BOOK
// ==================================================

void CustomerHomePage::removeSelectedBook()
{
    int row = cartTable->currentRow();

    if (row < 0) {
        return;
    }

    cartTable->removeRow(row);

    updateCartTotal();

    if (cartTable->rowCount() == 0) {
        cartStatusLabel->setText("Your cart is empty.");
    }
    else {
        cartStatusLabel->setText("Book removed from your order.");
    }
}


// ==================================================
// UPDATE CART TOTAL
// ==================================================

void CustomerHomePage::updateCartTotal()
{
    double total = 0.0;

    for (int row = 0; row < cartTable->rowCount(); row++)
    {
        total += cartTable->item(row, 4)
            ->data(Qt::UserRole).toDouble();
    }

    cartTotalLabel->setText(
        QString("Order Total: $%1").arg(
            total, 0, 'f', 2
        )
    );

    bool hasItems = cartTable->rowCount() > 0;

    checkoutButton->setEnabled(hasItems);
    removeBookButton->setEnabled(false);
}


// ==================================================
// FINALIZE ORDER
// ==================================================

void CustomerHomePage::finalizeOrder()
{
    if (cartTable->rowCount() == 0) {
        QMessageBox::warning(
            this,
            "Empty Order",
            "Add at least one book before finalizing your order."
        );
        return;
    }

    QMessageBox::StandardButton confirmation =
        QMessageBox::question(
            this,
            "Finalize Order",
            "Are you sure you want to place this order?",
            QMessageBox::Yes | QMessageBox::No
        );

    if (confirmation != QMessageBox::Yes) {
        return;
    }

    // Construct checkout JSON
    QJsonArray items;

    for (int row = 0; row < cartTable->rowCount(); row++)
    {
        QSpinBox *quantityBox =
            qobject_cast<QSpinBox *>(
                cartTable->cellWidget(row, 3)
            );

        if (!quantityBox) {
            continue;
        }

        QJsonObject item;

        item["book_id"] = cartTable->item(row, 5)->text();
        item["quantity"] = quantityBox->value();

        items.append(item);
    }

    QJsonObject body;
    body["items"] = items;

    QUrl url(apiBaseUrl + "/api/v1/orders");

    QNetworkRequest request(url);

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        "application/json"
    );

    request.setRawHeader(
        "Authorization",
        QByteArray("Bearer ") + accessToken.toUtf8()
    );

    request.setRawHeader("Accept", "application/json");

    checkoutButton->setEnabled(false);
    removeBookButton->setEnabled(false);
    cartStatusLabel->setText("Submitting your order...");

    QNetworkReply *reply = networkManager->post(
        request,
        QJsonDocument(body).toJson()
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
                statusCode != 201)
            {
                checkoutButton->setEnabled(
                    cartTable->rowCount() > 0
                );

                removeBookButton->setEnabled(
                    !cartTable->selectionModel()
                        ->selectedRows().isEmpty()
                );

                QString error = getErrorMessage(
                    responseData,
                    reply->errorString()
                );

                cartStatusLabel->setText(
                    "Checkout failed: " + error
                );

                QMessageBox::warning(
                    this,
                    "Checkout Failed",
                    error + "\n\nYour cart has been preserved."
                );

                reply->deleteLater();
                return;
            }

            QJsonDocument document =
                QJsonDocument::fromJson(responseData);

            QJsonObject response = document.object();

            QString orderId =
                response["order_id"].toVariant().toString();

            if (orderId.isEmpty()) {
                checkoutButton->setEnabled(true);

                QMessageBox::warning(
                    this,
                    "Checkout Response Error",
                    "The server created a response, but no order ID "
                    "was returned. Please check your order history "
                    "before attempting checkout again."
                );

                reply->deleteLater();
                return;
            }

            // Order was successfully created.
            cartTable->setRowCount(0);
            updateCartTotal();

            cartStatusLabel->setText(
                "Order #" + orderId + " was placed successfully."
            );

            QMessageBox::information(
                this,
                "Order Placed",
                "Your order was successfully submitted!\n\n"
                "Order ID: " + orderId +
                "\n\nYour HTML bill will now be retrieved."
            );

            // Refresh catalog because inventory has changed
            loadBooks();

            // Retrieve the saved HTML bill
            downloadBill(orderId);

            reply->deleteLater();
        }
    );
}


// ==================================================
// DOWNLOAD AND SAVE HTML BILL
// ==================================================

void CustomerHomePage::downloadBill(const QString &orderId)
{
    QUrl url(
        apiBaseUrl +
        "/api/v1/orders/" + orderId + "/bill"
    );

    QNetworkRequest request(url);

    request.setRawHeader(
        "Authorization",
        QByteArray("Bearer ") + accessToken.toUtf8()
    );

    request.setRawHeader(
        "Accept",
        "text/html"
    );

    QNetworkReply *reply = networkManager->get(request);

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply, orderId]()
        {
            int statusCode = reply->attribute(
                QNetworkRequest::HttpStatusCodeAttribute
            ).toInt();

            QByteArray html = reply->readAll();

            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200)
            {
                QMessageBox::warning(
                    this,
                    "Bill Retrieval Failed",
                    "Your order was successfully placed, but "
                    "the HTML bill could not be retrieved.\n\n" +
                    getErrorMessage(html, reply->errorString())
                );

                reply->deleteLater();
                return;
            }

            // Save under the user's Documents folder
            QString documentsPath =
                QStandardPaths::writableLocation(
                    QStandardPaths::DocumentsLocation
                );

            QString billDirectory =
                documentsPath + "/BookStoreBills";

            QDir directory;

            if (!directory.mkpath(billDirectory))
            {
                QMessageBox::warning(
                    this,
                    "Bill Save Failed",
                    "The bill was retrieved, but the local "
                    "bill folder could not be created."
                );

                reply->deleteLater();
                return;
            }

            QString billPath =
                billDirectory + "/order_" + orderId + ".html";

            QFile billFile(billPath);

            if (!billFile.open(QIODevice::WriteOnly))
            {
                QMessageBox::warning(
                    this,
                    "Bill Save Failed",
                    "Could not save the HTML bill:\n" +
                    billFile.errorString()
                );

                reply->deleteLater();
                return;
            }

            qint64 bytesWritten = billFile.write(html);
            billFile.close();

            if (bytesWritten != html.size())
            {
                QMessageBox::warning(
                    this,
                    "Bill Save Failed",
                    "The HTML bill could not be completely written."
                );

                reply->deleteLater();
                return;
            }

            QMessageBox::StandardButton openChoice =
                QMessageBox::question(
                    this,
                    "Bill Saved",
                    "Your HTML bill was saved successfully:\n\n" +
                    billPath +
                    "\n\nWould you like to open it now?",
                    QMessageBox::Yes | QMessageBox::No
                );

            if (openChoice == QMessageBox::Yes)
            {
                QDesktopServices::openUrl(
                    QUrl::fromLocalFile(billPath)
                );
            }

            reply->deleteLater();
        }
    );
}


// ==================================================
// ERROR MESSAGE HELPER
// ==================================================

QString CustomerHomePage::getErrorMessage(
    const QByteArray &responseData,
    const QString &fallback
) const
{
    QJsonDocument document =
        QJsonDocument::fromJson(responseData);

    if (document.isObject())
    {
        QJsonObject object = document.object();

        QString error = object["error"].toString();

        if (error.isEmpty()) {
            error = object["message"].toString();
        }

        if (!error.isEmpty()) {
            return error;
        }
    }

    return fallback;
}


// ==================================================
// NAVIGATION
// ==================================================

void CustomerHomePage::showBooksPage()
{
    contentStack->setCurrentIndex(0);
}


void CustomerHomePage::showOrderPage()
{
    contentStack->setCurrentIndex(1);
}

void CustomerHomePage::enableLogoutButton()
{
    logoutButton->setEnabled(true);
}


void CustomerHomePage::searchBooks()
{
    QString keyword = searchInput->text().trimmed();

    if (keyword.isEmpty()) {
        loadBooks();
        return;
    }

    // Build the search URL
    QUrl url(apiBaseUrl + "/api/v1/books/search");

    QUrlQuery query;
    query.addQueryItem("q", keyword);
    url.setQuery(query);

    // Create request and add authentication
    QNetworkRequest request{url};

    request.setRawHeader(
        "Authorization",
        QString("Bearer %1").arg(accessToken).toUtf8()
    );

    QNetworkReply *reply = networkManager->get(request);

    qDebug() << "Search URL:" << request.url();

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {

        // Handle request errors
        if (reply->error() != QNetworkReply::NoError) {
            int statusCode = reply->attribute(
                QNetworkRequest::HttpStatusCodeAttribute
            ).toInt();

            QByteArray responseBody = reply->readAll();

            QString error = QString(
                "URL: %1\nHTTP Status: %2\nError: %3\nResponse: %4"
            ).arg(
                reply->url().toString(),
                QString::number(statusCode),
                reply->errorString(),
                QString::fromUtf8(responseBody)
            );

            QMessageBox::warning(this, "Search Failed", error);

            reply->deleteLater();
            return;
        }

        // Parse JSON response
        QJsonDocument document =
            QJsonDocument::fromJson(reply->readAll());

        if (!document.isArray()) {
            QMessageBox::warning(
                this,
                "Search Failed",
                "The server returned an unexpected response."
            );

            reply->deleteLater();
            return;
        }

        QJsonArray books = document.array();

        // Clear existing books
        booksTable->setRowCount(0);

        // Populate table
        for (const QJsonValue &value : books) {
            QJsonObject book = value.toObject();

            int row = booksTable->rowCount();
            booksTable->insertRow(row);

            booksTable->setItem(
                row, 0,
                new QTableWidgetItem(book["title"].toString())
            );

            booksTable->setItem(
                row, 1,
                new QTableWidgetItem(book["author"].toString())
            );

            booksTable->setItem(
                row, 2,
                new QTableWidgetItem(
                    QString("$%1").arg(
                        book["price"].toString().toDouble(),
                        0, 'f', 2
                    )
                )
            );

            booksTable->setItem(
                row, 3,
                new QTableWidgetItem(
                    QString::number(book["available_copies"].toInt())
                )
            );

            // Preserve hidden book ID column
            QString bookId = book["_id"].toString();

            if (bookId.isEmpty()) {
                bookId = book["id"].toString();
            }

            booksTable->setItem(
                row, 4,
                new QTableWidgetItem(bookId)
            );
        }

        reply->deleteLater();
    });
}

