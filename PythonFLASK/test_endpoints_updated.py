"""
Integration test for the 11 core Python Flask API endpoints.

Run from the PythonAPI folder:
    py -m pip install requests mysql-connector-python
    py test_endpoints.py

Workflow:
1. Register two temporary users through Java. Java hashes their passwords.
2. Update the second user's role to MANAGER in the auth database for testing.
3. Log both users in through Java and retain their Bearer tokens.
4. Exercise the Flask API using those tokens.

WARNING:
This test creates auth users, a book, and an order; reduces inventory; and
marks the order PAID. These records remain in the development databases.
Use development databases only.
"""

import sys
import uuid
import secrets

import mysql.connector
import requests


# ------------------------------------------------------------
# CONFIGURATION
# ------------------------------------------------------------

FLASK_BASE_URL = "http://localhost:5000"
JAVA_BASE_URL = "http://localhost:8080"

# Direct auth DB access is used only to promote the test manager account.
# Flask itself must never connect to this database.
AUTH_DB_CONFIG = {
    "host": "localhost",
    "user": "admin",
    "password": "298845",
    "database": "application_auth"
}

REQUEST_TIMEOUT = 15


# ------------------------------------------------------------
# JAVA AUTHENTICATION SETUP
# ------------------------------------------------------------

def register_user(username, password, name):
    """
    Register a user through Java.

    POST /api/auth/register
    JSON: {"username": "...", "password": "...", "name": "..."}
    Java creates the password hash and initially assigns CUSTOMER.
    """

    response = requests.post(
        f"{JAVA_BASE_URL}/api/auth/register",
        json={
            "username": username,
            "password": password,
            "name": name
        },
        timeout=REQUEST_TIMEOUT
    )

    if response.status_code != 201:
        raise RuntimeError(
            f"Java registration failed for {username}: "
            f"HTTP {response.status_code}: {response.text}"
        )

    return response.json()["user"]["id"]


def promote_test_manager(user_id):
    """
    Change the newly registered test user's role to MANAGER.

    This direct database update is only for test setup. The production
    application should not expose public manager self-registration.
    """

    connection = mysql.connector.connect(**AUTH_DB_CONFIG)
    cursor = connection.cursor()

    try:
        cursor.execute(
            "UPDATE Users SET role = 'MANAGER' WHERE id = %s",
            (user_id,)
        )

        if cursor.rowcount != 1:
            raise RuntimeError("Could not promote test manager account.")

        connection.commit()

    except Exception:
        connection.rollback()
        raise

    finally:
        cursor.close()
        connection.close()


def java_login(username, password, expected_role):
    """
    Log in through Java and return its access token.

    POST /api/auth/login
    JSON: {"username": "...", "password": "..."}
    """

    response = requests.post(
        f"{JAVA_BASE_URL}/api/auth/login",
        json={
            "username": username,
            "password": password
        },
        timeout=REQUEST_TIMEOUT
    )

    if response.status_code != 200:
        raise RuntimeError(
            f"Java login failed for {username}: "
            f"HTTP {response.status_code}: {response.text}"
        )

    payload = response.json()
    token = payload["access_token"]
    actual_role = payload["user"]["role"]

    if actual_role != expected_role:
        raise RuntimeError(
            f"{username}: expected role {expected_role}, got {actual_role}"
        )

    return token


def create_test_accounts():
    """Register customer and manager, promote manager, then log both in."""

    suffix = uuid.uuid4().hex[:8]

    customer_username = f"api_customer_{suffix}"
    manager_username = f"api_manager_{suffix}"

    # Java receives the plaintext passwords and hashes them itself.
    # These generated credentials exist only for this test run.
    customer_password = secrets.token_urlsafe(18)
    manager_password = secrets.token_urlsafe(18)

    print("\n--- Creating test accounts through Java ---")

    customer_id = register_user(
        customer_username,
        customer_password,
        "API Test Customer"
    )
    print(f"[PASS] Registered customer: {customer_username}")

    manager_id = register_user(
        manager_username,
        manager_password,
        "API Test Manager"
    )
    print(f"[PASS] Registered manager account: {manager_username}")

    # Registration creates CUSTOMER accounts; promote only this test user.
    promote_test_manager(manager_id)
    print("[PASS] Promoted test manager in application_auth.")

    print("\n--- Logging in through Java ---")

    customer_token = java_login(
        customer_username,
        customer_password,
        "CUSTOMER"
    )
    print("[PASS] Customer login; Bearer token received.")

    manager_token = java_login(
        manager_username,
        manager_password,
        "MANAGER"
    )
    print("[PASS] Manager login; Bearer token received.")

    return (
        customer_username,
        manager_username,
        customer_token,
        manager_token
    )


# ------------------------------------------------------------
# FLASK API TESTS
# ------------------------------------------------------------

def main():
    if input(
        "This test creates auth users, a book, and an order, "
        "and decreases inventory. Continue? (yes/no): "
    ).strip().lower() != "yes":
        print("Test cancelled.")
        return 0

    try:
        (
            customer_username,
            manager_username,
            customer_token,
            manager_token
        ) = create_test_accounts()

    except (requests.RequestException, mysql.connector.Error,
            RuntimeError, KeyError, ValueError) as exc:
        print(f"\n[FAIL] Test account setup: {exc}")
        return 1

    customer_headers = {
        "Authorization": f"Bearer {customer_token}"
    }
    manager_headers = {
        "Authorization": f"Bearer {manager_token}"
    }

    session = requests.Session()
    passed = 0
    failed = 0

    def test(name, method, path, headers, expected=(200,),
             params=None, body=None):
        nonlocal passed, failed

        try:
            response = session.request(
                method,
                f"{FLASK_BASE_URL}{path}",
                headers=headers,
                params=params,
                json=body,
                timeout=REQUEST_TIMEOUT
            )
        except requests.RequestException as exc:
            failed += 1
            print(f"[FAIL] {name}: request error: {exc}")
            return None

        if response.status_code in expected:
            passed += 1
            print(f"[PASS] {name}: HTTP {response.status_code}")
        else:
            failed += 1
            print(
                f"[FAIL] {name}: expected {expected}, "
                f"received {response.status_code}: {response.text[:400]}"
            )

        return response

    book_id = None
    order_id = None
    title = f"API Test Book {uuid.uuid4().hex[:8]}"

    print("\n--- Book catalog ---")
    test(
        "GET list books", "GET", "/api/v1/books",
        customer_headers, params={"limit": 10}
    )

    print("\n--- Manager book operations ---")
    response = test(
        "POST create book", "POST", "/api/v1/books",
        manager_headers, expected=(201,),
        body={
            "title": title,
            "author": "API Test Author",
            "price": "12.50",
            "available_copies": 5
        }
    )

    if response is None or response.status_code != 201:
        print("Cannot continue: test book creation failed.")
        return 1

    try:
        book_id = response.json()["book_id"]
    except (ValueError, KeyError):
        print("Create-book response did not contain book_id.")
        return 1

    test(
        "GET book by ID", "GET", f"/api/v1/books/{book_id}",
        customer_headers
    )
    test(
        "GET search books", "GET", "/api/v1/books/search",
        customer_headers, params={"q": title}
    )
    test(
        "PUT update book", "PUT", f"/api/v1/books/{book_id}",
        manager_headers,
        body={"price": "12.50", "available_copies": 5}
    )

    print("\n--- Customer order and billing ---")
    response = test(
        "POST create order", "POST", "/api/v1/orders",
        customer_headers, expected=(201,),
        body={"items": [{"book_id": book_id, "quantity": 2}]}
    )

    if response is None or response.status_code != 201:
        print("Cannot continue: test order creation failed.")
        return 1

    try:
        order_id = response.json()["order_id"]
    except (ValueError, KeyError):
        print("Create-order response did not contain order_id.")
        return 1

    test(
        "GET customer's own order", "GET",
        f"/api/v1/orders/{order_id}", customer_headers
    )
    test(
        "GET customer's HTML bill", "GET",
        f"/api/v1/orders/{order_id}/bill", customer_headers
    )

    print("\n--- Manager order operations ---")
    test(
        "GET all manager orders", "GET",
        "/api/v1/manager/orders", manager_headers,
        params={"limit": 20, "offset": 0}
    )
    test(
        "GET manager order detail", "GET",
        f"/api/v1/manager/orders/{order_id}", manager_headers
    )
    test(
        "PATCH mark order PAID", "PATCH",
        f"/api/v1/manager/orders/{order_id}/status", manager_headers,
        body={"status": "PAID"}
    )

    print("\n--- Inventory and authorization ---")
    response = test(
        "GET book after purchase", "GET",
        f"/api/v1/books/{book_id}", customer_headers
    )

    if response is not None and response.status_code == 200:
        try:
            remaining = response.json()["available_copies"]
            if remaining == 3:
                passed += 1
                print("[PASS] Inventory decreased from 5 to 3.")
            else:
                failed += 1
                print(f"[FAIL] Expected 3 copies remaining; got {remaining}.")
        except (ValueError, KeyError):
            failed += 1
            print("[FAIL] Could not read available_copies.")

    test(
        "Customer denied manager order list", "GET",
        "/api/v1/manager/orders", customer_headers, expected=(403,)
    )
    test(
        "Customer denied book creation", "POST",
        "/api/v1/books", customer_headers, expected=(403,),
        body={
            "title": "Unauthorized Test Book",
            "author": "Should Not Be Created",
            "price": "1.00",
            "available_copies": 1
        }
    )

    print("\n============== TEST SUMMARY ==============")
    print(f"Passed: {passed}")
    print(f"Failed: {failed}")
    print(f"Test customer: {customer_username}")
    print(f"Test manager:  {manager_username}")
    print(f"Test book ID:  {book_id}")
    print(f"Test order ID: {order_id}")
    print("Test records remain in the development databases.")
    print("==========================================")

    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
