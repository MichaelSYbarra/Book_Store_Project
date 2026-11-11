
import requests
import uuid
import json

# --------------------------------------------------
# Configuration
# --------------------------------------------------

BASE_URL = "http://localhost:8080"

# Generate a unique username for every test run.
USERNAME = "testuser_" + uuid.uuid4().hex[:8]

PASSWORD = "MyPassword123!"
NAME = "Test User"

session = requests.Session()


# --------------------------------------------------
# Helper function for displaying responses
# --------------------------------------------------

def show_response(response):
    print(f"\nHTTP Status: {response.status_code}")

    try:
        data = response.json()

        # Never print the actual authentication token.
        if "access_token" in data:
            data["access_token"] = "[REDACTED]"

        print(json.dumps(data, indent=4))

    except ValueError:
        print(response.text)


def check_status(response, expected):
    if response.status_code not in expected:
        print(f"FAILED: Expected HTTP {expected}")
        show_response(response)
        return False

    print(f"PASSED: HTTP {response.status_code}")
    return True


# --------------------------------------------------
# Test 1: Register
# --------------------------------------------------

def test_register():

    print("\n========== TEST 1: REGISTER ==========")

    payload = {
        "username": USERNAME,
        "password": PASSWORD,
        "name": NAME
    }

    response = session.post(
        f"{BASE_URL}/api/auth/register",
        json=payload,
        timeout=10
    )

    show_response(response)

    return check_status(response, [200, 201])


# --------------------------------------------------
# Test 2: Login
# --------------------------------------------------

def test_login():

    print("\n========== TEST 2: LOGIN ==========")

    payload = {
        "username": USERNAME,
        "password": PASSWORD
    }

    response = session.post(
        f"{BASE_URL}/api/auth/login",
        json=payload,
        timeout=10
    )

    show_response(response)

    if not check_status(response, [200]):
        return None

    data = response.json()
    token = data.get("access_token")

    if not token:
        print("FAILED: Login response did not contain access_token.")
        return None

    print("PASSED: Authentication token received.")
    return token


# --------------------------------------------------
# Test 3: Get current user
# --------------------------------------------------

def test_me(token):

    print("\n========== TEST 3: GET CURRENT USER ==========")

    response = session.get(
        f"{BASE_URL}/api/auth/me",
        headers={"Authorization": f"Bearer {token}"},
        timeout=10
    )

    show_response(response)

    return check_status(response, [200])


# --------------------------------------------------
# Test 4: Logout
# --------------------------------------------------

def test_logout(token):

    print("\n========== TEST 4: LOGOUT ==========")

    response = session.post(
        f"{BASE_URL}/api/auth/logout",
        headers={"Authorization": f"Bearer {token}"},
        timeout=10
    )

    show_response(response)

    return check_status(response, [200, 204])


# --------------------------------------------------
# Test 5: Verify token is revoked
# --------------------------------------------------

def test_revoked_token(token):

    print("\n========== TEST 5: REVOKED TOKEN ==========")

    response = session.get(
        f"{BASE_URL}/api/auth/me",
        headers={"Authorization": f"Bearer {token}"},
        timeout=10
    )

    show_response(response)

    return check_status(response, [401])


# --------------------------------------------------
# Main test runner
# --------------------------------------------------

def main():

    print("======================================")
    print("       AUTHENTICATION API TESTS       ")
    print("======================================")

    print(f"Server:   {BASE_URL}")
    print(f"Username: {USERNAME}")

    results = {}

    try:

        # Register
        results["Register"] = test_register()

        if not results["Register"]:
            print("\nRegistration failed. Stopping tests.")
            return

        # Login
        token = test_login()

        if not token:
            print("\nLogin failed. Stopping tests.")
            return

        # Verify current user
        results["Get current user"] = test_me(token)

        # Logout
        results["Logout"] = test_logout(token)

        # Verify token no longer works
        results["Token revocation"] = test_revoked_token(token)

    except requests.exceptions.ConnectionError:
        print("\nERROR: Could not connect to the Java authentication server.")
        print("Make sure AuthServer is running on port 8080.")

        return

    except requests.exceptions.Timeout:
        print("\nERROR: Request timed out.")

        return

    except requests.exceptions.RequestException as error:
        print(f"\nHTTP REQUEST ERROR: {error}")
        return

    # Final summary
    print("\n======================================")
    print("              TEST SUMMARY            ")
    print("======================================")

    for test, passed in results.items():
        status = "PASSED" if passed else "FAILED"
        print(f"{test}: {status}")

    total = len(results)
    passed = sum(results.values())

    print("--------------------------------------")
    print(f"Results: {passed}/{total} tests passed")
    print("======================================")


if __name__ == "__main__":
    main()
