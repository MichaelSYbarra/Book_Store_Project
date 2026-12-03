
import os
import html
import uuid
import logging
from decimal import Decimal, InvalidOperation
from pathlib import Path
from functools import wraps

import requests
import mysql.connector

from bson.decimal128 import Decimal128
from dotenv import load_dotenv
from flask import Flask, request, jsonify, g, send_file
from pymongo import MongoClient


# ============================================================
# CONFIGURATION
# ============================================================

load_dotenv(Path(__file__).with_name(".env"))

app = Flask(__name__)

# Console logging for integration testing. INFO shows request/authentication flow;
# DEBUG can be enabled later if more detail is needed.
logging.basicConfig(
    level=os.getenv("LOG_LEVEL", "INFO").upper(),
    format="%(asctime)s [%(levelname)s] %(name)s: %(message)s"
)
app.logger.setLevel(os.getenv("LOG_LEVEL", "INFO").upper())

AUTH_URL = (os.getenv("AUTH_SERVER_URL") or "").rstrip("/")
SERVICE_SECRET = os.getenv("SERVICE_SHARED_SECRET")

MONGO_CLIENT = MongoClient(os.getenv("MONGO_URI"))
MONGO_DB = MONGO_CLIENT[os.getenv("MONGO_DATABASE", "bookstore")]
BOOKS = MONGO_DB["books"]

MYSQL_CONFIG = {
    "host": os.getenv("MYSQL_HOST"),
    "port": int(os.getenv("MYSQL_PORT", "3306")),
    "user": os.getenv("MYSQL_USER"),
    "password": os.getenv("MYSQL_PASSWORD"),
    "database": os.getenv("MYSQL_DATABASE", "bookstore_orders")
}

BILL_DIR = Path(__file__).with_name("bills")
BILL_DIR.mkdir(exist_ok=True)


@app.before_request
def log_incoming_request():
    """Log each incoming request without exposing credentials or request bodies."""
    g.request_id = uuid.uuid4().hex[:8]
    auth_header = request.headers.get("Authorization", "")
    has_bearer = auth_header.startswith("Bearer ") and bool(auth_header[7:].strip())

    app.logger.info(
        "[REQ %s] Incoming %s %s | remote=%s | authorization_present=%s | "
        "bearer_format_valid=%s",
        g.request_id,
        request.method,
        request.path,
        request.remote_addr,
        bool(auth_header),
        has_bearer
    )


@app.after_request
def log_outgoing_response(response):
    """Log the response status for the matching incoming request."""
    request_id = getattr(g, "request_id", "unknown")
    app.logger.info(
        "[REQ %s] Completed %s %s -> HTTP %s",
        request_id,
        request.method,
        request.path,
        response.status_code
    )
    response.headers["X-Request-ID"] = request_id
    return response


def log_startup_configuration():
    """Report whether required settings exist, without printing secret values."""
    app.logger.info("========== BOOKSTORE FLASK STARTUP ==========")
    app.logger.info("Auth server URL configured: %s", bool(AUTH_URL))
    app.logger.info("Auth server URL: %s", AUTH_URL or "MISSING")
    app.logger.info("Service shared secret configured: %s", bool(SERVICE_SECRET))
    app.logger.info("Mongo URI configured: %s", bool(os.getenv("MONGO_URI")))
    app.logger.info("Mongo database: %s", os.getenv("MONGO_DATABASE", "bookstore"))
    app.logger.info("MySQL host configured: %s", bool(MYSQL_CONFIG.get("host")))
    app.logger.info("MySQL database: %s", MYSQL_CONFIG.get("database"))
    app.logger.info("Log level: %s", app.logger.getEffectiveLevel())
    app.logger.info("=============================================")


def mysql_connection():
    """Create a connection to the orders database only."""
    return mysql.connector.connect(**MYSQL_CONFIG)


# ============================================================
# AUTHENTICATION AND AUTHORIZATION
# ============================================================

def require_auth(function):
    """
    Requires Authorization: Bearer <token>.

    Validates the token through Java's internal endpoint.
    The Flask service never connects to application_auth.
    """

    @wraps(function)
    def wrapper(*args, **kwargs):
        request_id = getattr(g, "request_id", "unknown")
        auth_header = request.headers.get("Authorization", "")

        app.logger.info(
            "[AUTH %s] Starting authentication for endpoint=%s",
            request_id,
            request.endpoint
        )

        if not auth_header.startswith("Bearer "):
            app.logger.warning(
                "[AUTH %s] Rejected: Authorization header missing or not Bearer format",
                request_id
            )
            return jsonify({"error": "Bearer token required"}), 401

        token = auth_header.split(" ", 1)[1].strip()

        if not token:
            app.logger.warning("[AUTH %s] Rejected: Bearer token was empty", request_id)
            return jsonify({"error": "Bearer token required"}), 401

        if not AUTH_URL:
            app.logger.error(
                "[AUTH %s] AUTH_SERVER_URL is missing; cannot contact Java",
                request_id
            )
            return jsonify({"error": "Authentication service is not configured"}), 503

        if not SERVICE_SECRET:
            app.logger.error(
                "[AUTH %s] SERVICE_SHARED_SECRET is missing; cannot authenticate Flask to Java",
                request_id
            )
            return jsonify({"error": "Authentication service is not configured"}), 503

        validation_url = f"{AUTH_URL}/api/internal/tokens/validate"
        app.logger.info(
            "[AUTH %s] Calling Java token validation | url=%s | "
            "bearer_token_present=true | service_key_present=true | timeout=5s",
            request_id,
            validation_url
        )

        try:
            response = requests.post(
                validation_url,
                headers={
                    "Authorization": f"Bearer {token}",
                    "X-Service-Key": SERVICE_SECRET
                },
                timeout=5
            )

            # Avoid logging credentials. If Java unexpectedly echoes either value,
            # redact it before writing the response body to the application log.
            safe_response_text = response.text[:1000]
            safe_response_text = safe_response_text.replace(token, "[REDACTED_TOKEN]")
            safe_response_text = safe_response_text.replace(SERVICE_SECRET, "[REDACTED_SERVICE_KEY]")

            app.logger.info(
                "[AUTH %s] Java validation response | status=%s | content_type=%s | body=%s",
                request_id,
                response.status_code,
                response.headers.get("Content-Type", "unknown"),
                safe_response_text
            )

            if response.status_code != 200:
                app.logger.warning(
                    "[AUTH %s] Java rejected validation request; Flask will return 401. "
                    "Check Java response above for invalid token vs service-key rejection.",
                    request_id
                )
                return jsonify({"error": "Invalid or expired token"}), 401

            response_data = response.json()
            user = response_data["user"]

            if not isinstance(user, dict):
                raise TypeError("Java validation response 'user' field was not an object")

            g.user = user
            app.logger.info(
                "[AUTH %s] Authentication successful | user_id=%s | username=%s | role=%s",
                request_id,
                user.get("id", "missing"),
                user.get("username", "missing"),
                user.get("role", "missing")
            )

        except requests.Timeout:
            app.logger.exception(
                "[AUTH %s] Timed out waiting for Java token validation",
                request_id
            )
            return jsonify({"error": "Authentication service unavailable"}), 503
        except requests.RequestException:
            app.logger.exception(
                "[AUTH %s] Could not communicate with Java token validation endpoint",
                request_id
            )
            return jsonify({"error": "Authentication service unavailable"}), 503
        except (ValueError, KeyError, TypeError):
            app.logger.exception(
                "[AUTH %s] Java returned an invalid authentication response",
                request_id
            )
            return jsonify({"error": "Invalid authentication response"}), 502

        app.logger.info(
            "[AUTH %s] Authorization passed; executing endpoint=%s",
            request_id,
            request.endpoint
        )
        return function(*args, **kwargs)

    return wrapper


def require_manager(function):
    """Requires an authenticated user with the MANAGER role."""

    @wraps(function)
    @require_auth
    def wrapper(*args, **kwargs):
        request_id = getattr(g, "request_id", "unknown")
        role = g.user.get("role")

        app.logger.info(
            "[AUTHZ %s] Manager permission check | user_id=%s | role=%s",
            request_id,
            g.user.get("id", "missing"),
            role
        )

        if role != "MANAGER":
            app.logger.warning(
                "[AUTHZ %s] Manager permission denied | user_id=%s | role=%s",
                request_id,
                g.user.get("id", "missing"),
                role
            )
            return jsonify({"error": "Manager access required"}), 403

        app.logger.info("[AUTHZ %s] Manager permission granted", request_id)
        return function(*args, **kwargs)

    return wrapper

def convert_order_money(order):
    order["total_price"] = str(order["total_price"])

    for item in order.get("items", []):
        item["unit_price"] = str(item["unit_price"])
        item["line_total"] = str(item["line_total"])

    return order


# ============================================================
# SHARED HELPERS
# ============================================================

def book_to_json(book):
    """Convert MongoDB book values into JSON-friendly values."""
    book["price"] = str(book["price"].to_decimal())
    book["_id"] = str(book["_id"])

    if "average_rating" in book:
        book["average_rating"] = str(
            book["average_rating"].to_decimal()
        )

    for field in ("created_at", "updated_at"):
        if field in book:
            book[field] = book[field].isoformat()

    return book


def get_order(order_id):
    """Retrieve one order and its associated items from MySQL."""
    connection = mysql_connection()
    cursor = connection.cursor(dictionary=True)

    try:
        cursor.execute(
            "SELECT * FROM Orders WHERE id = %s",
            (order_id,)
        )
        order = cursor.fetchone()

        if not order:
            return None

        cursor.execute(
            "SELECT * FROM OrderItems WHERE order_id = %s",
            (order_id,)
        )
        order["items"] = cursor.fetchall()

        order["created_at"] = order["created_at"].isoformat()
        order["updated_at"] = order["updated_at"].isoformat()

        return convert_order_money(order)

    finally:
        cursor.close()
        connection.close()


def restore_inventory(reserved):
    """Restore inventory for books reserved by a failed order."""
    for book_id, quantity in reserved:
        BOOKS.update_one(
            {"_id": book_id},
            {"$inc": {"available_copies": quantity}}
        )


def generate_bill(order_id, customer_id, items, total):
    """Generate and save a printable HTML bill."""
    rows = ""

    for item in items:
        rows += f"""
        <tr>
            <td>{html.escape(item['book_title'])}</td>
            <td>{item['quantity']}</td>
            <td>${item['unit_price']:.2f}</td>
            <td>${item['line_total']:.2f}</td>
        </tr>
        """

    bill = f"""
    <!DOCTYPE html>
    <html>
    <head>
        <title>Bookstore Bill #{order_id}</title>
        <style>
            body {{ font-family: Arial, sans-serif; margin: 40px; }}
            table {{ border-collapse: collapse; width: 100%; }}
            th, td {{ border: 1px solid #ccc; padding: 10px; }}
            th {{ background: #eee; }}
            .total {{ text-align: right; font-weight: bold; }}
        </style>
    </head>
    <body>
        <h1>Bookstore Purchase Bill</h1>
        <p>Order ID: {order_id}</p>
        <p>Customer ID: {customer_id}</p>
        <table>
            <tr>
                <th>Book</th>
                <th>Quantity</th>
                <th>Unit Price</th>
                <th>Line Total</th>
            </tr>
            {rows}
        </table>
        <h3 class="total">Total: ${total:.2f}</h3>
    </body>
    </html>
    """

    path = BILL_DIR / f"order_{order_id}.html"
    path.write_text(bill, encoding="utf-8")

    return path


# ============================================================
# BOOK CATALOG ENDPOINTS
# ============================================================

# GET /api/v1/books
# Requires: Bearer token.
# Optional query parameter: ?limit=50 (maximum 100).
# Returns a list of books with title, author, price, and inventory.
@app.get("/api/v1/books")
@require_auth
def list_books():
    request_id = getattr(g, "request_id", "unknown")
    app.logger.info("[BOOKS %s] Listing books requested by user_id=%s", request_id, g.user.get("id"))
    try:
        limit = min(max(int(request.args.get("limit", 50)), 1), 100)
    except ValueError:
        return jsonify({"error": "Invalid limit"}), 400

    books = list(BOOKS.find().limit(limit))
    app.logger.info("[BOOKS %s] MongoDB returned %s book(s)", request_id, len(books))
    return jsonify([book_to_json(book) for book in books])


# GET /api/v1/books/search?q=keyword
# Requires: Bearer token.
# Requires query parameter: q (matches title or author).
@app.get("/api/v1/books/search")
@require_auth
def search_books():
    keyword = request.args.get("q", "").strip()

    if not keyword:
        return jsonify({"error": "Search keyword required"}), 400

    pattern = {"$regex": keyword, "$options": "i"}

    books = list(BOOKS.find({
        "$or": [
            {"title": pattern},
            {"author": pattern}
        ]
    }))

    return jsonify([book_to_json(book) for book in books])


# GET /api/v1/books/<book_id>
# Requires: Bearer token.
# Requires: A valid book UUID in the URL.
@app.get("/api/v1/books/<book_id>")
@require_auth
def get_book(book_id):
    book = BOOKS.find_one({"_id": book_id})

    if not book:
        return jsonify({"error": "Book not found"}), 404

    return jsonify(book_to_json(book))


# POST /api/v1/books
# Requires: Bearer token from a MANAGER.
# JSON body: {"title": "...", "author": "...",
#             "price": 19.99, "available_copies": 25}
@app.post("/api/v1/books")
@require_manager
def add_book():
    request_id = getattr(g, "request_id", "unknown")
    app.logger.info("[BOOKS %s] Create-book request from manager user_id=%s", request_id, g.user.get("id"))
    data = request.get_json(silent=True) or {}

    title = data.get("title")
    author = data.get("author")

    if not isinstance(title, str) or not title.strip():
        return jsonify({"error": "Book title required"}), 400

    if not isinstance(author, str) or not author.strip():
        return jsonify({"error": "Book author required"}), 400

    try:
        price = Decimal(str(data["price"]))
        copies = data["available_copies"]

        if not price.is_finite() or price < 0:
            raise ValueError()

        if type(copies) is not int or copies < 0:
            raise ValueError()

    except (KeyError, InvalidOperation, ValueError, TypeError):
        return jsonify({"error": "Invalid price or inventory"}), 400

    from datetime import datetime, timezone

    now = datetime.now(timezone.utc)

    book = {
        "_id": str(uuid.uuid4()),
        "title": title.strip(),
        "author": author.strip(),
        "price": Decimal128(price),
        "available_copies": copies,
        "average_rating": Decimal128(Decimal("0.00")),
        "review_count": 0,
        "created_at": now,
        "updated_at": now
    }

    app.logger.info(
        "[BOOKS %s] Inserting book into MongoDB | title=%r | author=%r | copies=%s",
        request_id, book["title"], book["author"], book["available_copies"]
    )
    BOOKS.insert_one(book)
    app.logger.info("[BOOKS %s] Book created successfully | book_id=%s", request_id, book["_id"])

    return jsonify({
        "message": "Book created",
        "book_id": book["_id"]
    }), 201


# PUT /api/v1/books/<book_id>
# Requires: Bearer token from a MANAGER.
# JSON body: One or more of title, author, price,
#            available_copies. Only supplied fields are updated.
@app.put("/api/v1/books/<book_id>")
@require_manager
def update_book(book_id):
    data = request.get_json(silent=True) or {}

    allowed = {"title", "author", "price", "available_copies"}
    updates = {}

    for field in ("title", "author"):
        if field in data:
            if not isinstance(data[field], str) or not data[field].strip():
                return jsonify({"error": f"Invalid {field}"}), 400
            updates[field] = data[field].strip()

    if "price" in data:
        try:
            price = Decimal(str(data["price"]))
            if not price.is_finite() or price < 0:
                raise ValueError()
            updates["price"] = Decimal128(price)
        except (InvalidOperation, ValueError, TypeError):
            return jsonify({"error": "Invalid price"}), 400

    if "available_copies" in data:
        copies = data["available_copies"]
        if type(copies) is not int or copies < 0:
            return jsonify({"error": "Invalid inventory"}), 400
        updates["available_copies"] = copies

    if not updates or set(data) - allowed:
        return jsonify({"error": "Invalid or missing update fields"}), 400

    from datetime import datetime, timezone
    updates["updated_at"] = datetime.now(timezone.utc)

    result = BOOKS.update_one(
        {"_id": book_id},
        {"$set": updates}
    )

    if result.matched_count == 0:
        return jsonify({"error": "Book not found"}), 404

    return jsonify({"message": "Book updated"})


# ============================================================
# CUSTOMER ORDER AND BILLING ENDPOINTS
# ============================================================

# POST /api/v1/orders
# Requires: Bearer token from a CUSTOMER.
# JSON body:
# {"items": [{"book_id": "<UUID>", "quantity": 2}]}
# Prices and totals are calculated by the server.
# Inventory is reserved immediately when the order is placed.
@app.post("/api/v1/orders")
@require_auth
def create_order():
    if g.user.get("role") != "CUSTOMER":
        return jsonify({"error": "Customer access required"}), 403

    data = request.get_json(silent=True) or {}
    requested_items = data.get("items")

    if not isinstance(requested_items, list) or not requested_items:
        return jsonify({"error": "At least one order item required"}), 400

    quantities = {}

    for item in requested_items:
        if not isinstance(item, dict):
            return jsonify({"error": "Invalid order item"}), 400

        book_id = item.get("book_id")
        quantity = item.get("quantity")

        if not isinstance(book_id, str) or not book_id:
            return jsonify({"error": "Invalid book ID"}), 400

        if type(quantity) is not int or quantity <= 0:
            return jsonify({"error": "Quantity must be positive"}), 400

        quantities[book_id] = quantities.get(book_id, 0) + quantity

    items = []
    reserved = []
    total = Decimal("0.00")

    try:
        # Retrieve current book information and calculate prices.
        for book_id, quantity in quantities.items():
            book = BOOKS.find_one({"_id": book_id})

            if not book:
                raise ValueError(f"Book not found: {book_id}")

            price = book["price"].to_decimal()
            line_total = price * quantity

            items.append({
                "book_id": book_id,
                "book_title": book["title"],
                "quantity": quantity,
                "unit_price": price,
                "line_total": line_total
            })

            total += line_total

        # Atomically reserve each book's inventory.
        for item in items:
            result = BOOKS.update_one(
                {
                    "_id": item["book_id"],
                    "available_copies": {"$gte": item["quantity"]}
                },
                {
                    "$inc": {
                        "available_copies": -item["quantity"]
                    }
                }
            )

            if result.modified_count == 0:
                raise ValueError(
                    f"Insufficient inventory: {item['book_title']}"
                )

            reserved.append((item["book_id"], item["quantity"]))

        # Create the order and its items in one MySQL transaction.
        connection = mysql_connection()
        cursor = connection.cursor()

        try:
            connection.start_transaction()

            cursor.execute("""
                INSERT INTO Orders (customer_id, status, total_price)
                VALUES (%s, 'PENDING', %s)
            """, (g.user["id"], total))

            order_id = cursor.lastrowid

            for item in items:
                cursor.execute("""
                    INSERT INTO OrderItems (
                        order_id, book_id, book_title,
                        quantity, unit_price, line_total
                    )
                    VALUES (%s, %s, %s, %s, %s, %s)
                """, (
                    order_id,
                    item["book_id"],
                    item["book_title"],
                    item["quantity"],
                    item["unit_price"],
                    item["line_total"]
                ))

            bill_path = generate_bill(
                order_id, g.user["id"], items, total
            )

            connection.commit()

        except Exception:
            connection.rollback()
            if "bill_path" in locals() and bill_path.exists():
                bill_path.unlink()
            raise

        finally:
            cursor.close()
            connection.close()

        return jsonify({
            "message": "Order created",
            "order_id": order_id,
            "status": "PENDING",
            "total_price": str(total),
            "bill_url": f"/api/v1/orders/{order_id}/bill"
        }), 201

    except ValueError as error:
        restore_inventory(reserved)
        return jsonify({"error": str(error)}), 400

    except Exception:
        restore_inventory(reserved)
        app.logger.exception("Order creation failed")
        return jsonify({"error": "Could not create order"}), 500


# GET /api/v1/orders/<order_id>
# Requires: Bearer token.
# Customers may view only their own orders.
# Managers may view any order.
@app.get("/api/v1/orders/<int:order_id>")
@require_auth
def view_order(order_id):
    order = get_order(order_id)

    if not order:
        return jsonify({"error": "Order not found"}), 404

    if (
        g.user.get("role") != "MANAGER"
        and order["customer_id"] != g.user["id"]
    ):
        return jsonify({"error": "Access denied"}), 403

    return jsonify(order)


# GET /api/v1/orders/<order_id>/bill
# Requires: Bearer token.
# Customers may retrieve only their own bill.
# Managers may retrieve any bill.
# Returns the saved bill as an HTML file.
@app.get("/api/v1/orders/<int:order_id>/bill")
@require_auth
def get_bill(order_id):
    connection = mysql_connection()
    cursor = connection.cursor(dictionary=True)

    try:
        cursor.execute(
            "SELECT customer_id FROM Orders WHERE id = %s",
            (order_id,)
        )
        order = cursor.fetchone()
    finally:
        cursor.close()
        connection.close()

    if not order:
        return jsonify({"error": "Order not found"}), 404

    if (
        g.user.get("role") != "MANAGER"
        and order["customer_id"] != g.user["id"]
    ):
        return jsonify({"error": "Access denied"}), 403

    path = BILL_DIR / f"order_{order_id}.html"

    if not path.exists():
        return jsonify({"error": "Bill not found"}), 404

    return send_file(path, mimetype="text/html")


# ============================================================
# MANAGER ORDER MANAGEMENT ENDPOINTS
# ============================================================

# GET /api/v1/manager/orders
# Requires: Bearer token from a MANAGER.
# Optional query parameters: status=PENDING or PAID,
#                            limit=50, offset=0.
# Returns all matching orders across all customers.
@app.get("/api/v1/manager/orders")
@require_manager
def list_all_orders():
    status = request.args.get("status")
    if status and status not in ("PENDING", "PAID"):
        return jsonify({"error": "Invalid status"}), 400

    try:
        limit = min(max(int(request.args.get("limit", 50)), 1), 100)
        offset = max(int(request.args.get("offset", 0)), 0)
    except ValueError:
        return jsonify({"error": "Invalid pagination"}), 400

    connection = mysql_connection()
    cursor = connection.cursor(dictionary=True)

    try:
        query = "SELECT * FROM Orders"
        params = []

        if status:
            query += " WHERE status = %s"
            params.append(status)

        query += " ORDER BY created_at DESC LIMIT %s OFFSET %s"
        params.extend([limit, offset])

        cursor.execute(query, tuple(params))
        orders = cursor.fetchall()

        for order in orders:
            order["created_at"] = order["created_at"].isoformat()
            order["updated_at"] = order["updated_at"].isoformat()

        return jsonify(orders)

    finally:
        cursor.close()
        connection.close()


# GET /api/v1/manager/orders/<order_id>
# Requires: Bearer token from a MANAGER.
# Returns the selected order and all associated items.
@app.get("/api/v1/manager/orders/<int:order_id>")
@require_manager
def manager_view_order(order_id):
    order = get_order(order_id)

    if not order:
        return jsonify({"error": "Order not found"}), 404

    return jsonify(order)


# PATCH /api/v1/manager/orders/<order_id>/status
# Requires: Bearer token from a MANAGER.
# JSON body: {"status": "PAID"} or {"status": "PENDING"}.
@app.patch("/api/v1/manager/orders/<int:order_id>/status")
@require_manager
def update_order_status(order_id):
    data = request.get_json(silent=True) or {}
    status = data.get("status")

    if status not in ("PENDING", "PAID"):
        return jsonify({"error": "Status must be PENDING or PAID"}), 400

    connection = mysql_connection()
    cursor = connection.cursor()

    try:
        cursor.execute(
            "UPDATE Orders SET status = %s WHERE id = %s",
            (status, order_id)
        )
        connection.commit()

        if cursor.rowcount == 0:
            cursor.execute(
                "SELECT id FROM Orders WHERE id = %s",
                (order_id,)
            )
            if not cursor.fetchone():
                return jsonify({"error": "Order not found"}), 404

        return jsonify({
            "message": "Order status updated",
            "order_id": order_id,
            "status": status
        })

    finally:
        cursor.close()
        connection.close()


# ============================================================
# START SERVER
# ============================================================

if __name__ == "__main__":
    port = int(os.getenv("FLASK_PORT", "5000"))
    log_startup_configuration()
    app.logger.info("Starting Flask server on 0.0.0.0:%s", port)
    app.run(host="0.0.0.0", port=port, debug=False)
