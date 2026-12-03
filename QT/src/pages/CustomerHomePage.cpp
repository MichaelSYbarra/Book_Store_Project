
#include "CustomerHomePage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

#include <QUrl>
#include <QByteArray>


CustomerHomePage::CustomerHomePage(
    const QString &customerName,
    const QString &token,
    QWidget *parent
)
    : QWidget(parent)
{
    accessToken = token;

    // Flask API address
    apiBaseUrl = "http://localhost:5000";

    // Network manager
    networkManager = new QNetworkAccessManager(this);

    // Main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // -------------------------------
    // Header
    // -------------------------------

    QHBoxLayout *headerLayout = new QHBoxLayout();

    QLabel *titleLabel = new QLabel("Book Store");
    titleLabel->setStyleSheet(
        "font-size: 22px;"
        "font-weight: bold;"
    );

    welcomeLabel = new QLabel(
        "Welcome, " + customerName
    );

    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(welcomeLabel);

    mainLayout->addLayout(headerLayout);

    // -------------------------------
    // Navigation buttons
    // -------------------------------

    QHBoxLayout *navigationLayout = new QHBoxLayout();

    booksButton = new QPushButton("Books");
    orderButton = new QPushButton("My Order");

    navigationLayout->addWidget(booksButton);
    navigationLayout->addWidget(orderButton);

    mainLayout->addLayout(navigationLayout);

    // -------------------------------
    // Content area
    // -------------------------------

    contentStack = new QStackedWidget();

    // ===============================
    // BOOKS PAGE
    // ===============================

    QWidget *booksPage = new QWidget();
    QVBoxLayout *booksLayout = new QVBoxLayout(booksPage);

    QLabel *booksTitle = new QLabel("Book Catalog");
    booksTitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
    );

    // Refresh button
    refreshButton = new QPushButton("Refresh Books");

    // Status message
    booksStatusLabel = new QLabel("Loading books...");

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

    // Hide internal ID column
    booksTable->setColumnHidden(4, true);

    // Table behavior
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

    booksLayout->addWidget(booksTitle);
    booksLayout->addWidget(refreshButton);
    booksLayout->addWidget(booksStatusLabel);
    booksLayout->addWidget(booksTable);

    // ===============================
    // ORDER PAGE
    // ===============================

    QWidget *orderPage = new QWidget();
    QVBoxLayout *orderLayout = new QVBoxLayout(orderPage);

    QLabel *orderTitle = new QLabel("My Order");

    orderTitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
    );

    QLabel *orderPlaceholder = new QLabel(
        "Your shopping cart will appear here."
    );

    orderLayout->addWidget(orderTitle);
    orderLayout->addWidget(orderPlaceholder);
    orderLayout->addStretch();

    // Add pages to stack
    contentStack->addWidget(booksPage);
    contentStack->addWidget(orderPage);

    contentStack->setStyleSheet(
        "QStackedWidget {"
        "background-color: white;"
        "border: 1px solid #aaaaaa;"
        "}"
    );

    mainLayout->addWidget(contentStack);

    // -------------------------------
    // Connections
    // -------------------------------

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

    // Default page
    contentStack->setCurrentIndex(0);

    // Basic styling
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

    QUrl url(
        apiBaseUrl + "/api/v1/books?limit=100"
    );

    QNetworkRequest request(url);

    // Attach Java-issued Bearer token
    request.setRawHeader(
        "Authorization",
        QByteArray("Bearer ") + accessToken.toUtf8()
    );

    request.setRawHeader(
        "Accept",
        "application/json"
    );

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

            // Check for network or HTTP errors
            if (reply->error() != QNetworkReply::NoError ||
                statusCode != 200)
            {
                QJsonDocument errorDocument =
                    QJsonDocument::fromJson(responseData);

                QString errorMessage =
                    errorDocument.object()["error"].toString();

                if (errorMessage.isEmpty()) {
                    errorMessage = reply->errorString();
                }

                booksStatusLabel->setText(
                    "Could not load books: " + errorMessage
                );

                reply->deleteLater();
                return;
            }

            // Parse JSON response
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

            // Populate table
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

                QString price =
                    book["price"].toString();

                int availableCopies =
                    book["available_copies"].toInt();

                QString bookId =
                    book["_id"].toString();

                // Title
                booksTable->setItem(
                    row,
                    0,
                    new QTableWidgetItem(title)
                );

                // Author
                booksTable->setItem(
                    row,
                    1,
                    new QTableWidgetItem(author)
                );

                // Price
                bool priceValid = false;
                double priceValue = price.toDouble(&priceValid);

                QString formattedPrice = priceValid
                    ? QString("$%1").arg(priceValue, 0, 'f', 2)
                    : "$" + price;

                booksTable->setItem(
                    row,
                    2,
                    new QTableWidgetItem(formattedPrice)
                );

                // Inventory
                booksTable->setItem(
                    row,
                    3,
                    new QTableWidgetItem(
                        QString::number(availableCopies)
                    )
                );

                // Internal book ID
                booksTable->setItem(
                    row,
                    4,
                    new QTableWidgetItem(bookId)
                );
            }

            if (booksTable->rowCount() == 0) {
                booksStatusLabel->setText(
                    "No books were found."
                );
            }
            else {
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
