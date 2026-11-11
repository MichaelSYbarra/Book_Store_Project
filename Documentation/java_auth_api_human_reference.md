# Java Authentication API — Developer Reference

**Purpose:** Reference for integrating the Java authentication server with the Qt desktop applications and other backend services.

## 1. Service overview

- **Base URL (local development):** `http://localhost:8080`
- **API prefix:** `/api`
- **Request/response format:** JSON (`Content-Type: application/json` for JSON request bodies)
- **Authentication scheme:** Bearer access token
- **Token lifetime:** 3,600 seconds (1 hour)
- **User roles returned by the server:** `CUSTOMER`, `MANAGER`
- **Registration behavior:** Public registration always creates a `CUSTOMER`. The registration endpoint does not accept a role field.

The server's configured port comes from `PORT` in the Java server's `.env` file. Use the actual host and port for the environment being targeted.

## 2. Endpoint summary

| Method | Path | Authentication | Purpose |
|---|---|---|---|
| `POST` | `/api/auth/register` | None | Create a customer account |
| `POST` | `/api/auth/login` | None | Verify credentials and create a session |
| `GET` | `/api/auth/me` | Bearer token | Return the authenticated user's profile |
| `POST` | `/api/auth/logout` | Bearer token | Revoke the current session |
| `POST` | `/api/internal/tokens/validate` | Bearer token + `X-Service-Key` | Validate a user's token for an internal service |

## 3. Endpoint details

### 3.1 Register

`POST /api/auth/register`

Creates a new customer account. No authentication is required.

**Request headers**
```http
Content-Type: application/json
```

**JSON body**
```json
{
  "username": "sample_user",
  "password": "ExamplePassword123!",
  "name": "Sample User"
}
```

**Validation implemented**
- `username`: required string matching `[A-Za-z0-9_.-]{3,50}`.
- `password`: required string with at least 12 Java characters.
- `name`: required string, maximum 100 characters.
- The server assigns the role `CUSTOMER`; a client-supplied role is not used.
- The password is hashed with BCrypt (cost factor 12) before storage.

**Success — HTTP 201**
```json
{
  "success": true,
  "message": "User created successfully",
  "user": {
    "id": 123,
    "username": "sample_user",
    "name": "Sample User",
    "role": "CUSTOMER"
  }
}
```

**Other responses**
- `400 Bad Request`: missing/invalid required field or validation failure.
- `409 Conflict`: username already exists.
- `500 Internal Server Error`: unexpected server/database error.

### 3.2 Login

`POST /api/auth/login`

Checks the username and password. On success, creates a session and returns an opaque access token.

**Request headers**
```http
Content-Type: application/json
```

**JSON body**
```json
{
  "username": "sample_user",
  "password": "ExamplePassword123!"
}
```

**Success — HTTP 200**
```json
{
  "success": true,
  "access_token": "<ACCESS_TOKEN>",
  "token_type": "Bearer",
  "expires_in": 3600,
  "user": {
    "id": 123,
    "username": "sample_user",
    "name": "Sample User",
    "role": "CUSTOMER"
  }
}
```

**Other responses**
- `400 Bad Request`: missing/invalid required field.
- `401 Unauthorized`: invalid username or password.
- `500 Internal Server Error`: unexpected server/database error.

**Client handling**
- Keep the `access_token` securely for the authenticated session.
- Send it on protected requests using `Authorization: Bearer <ACCESS_TOKEN>`.
- Do not log, print, or expose the token.
- Treat `expires_in` as seconds. The current implementation sets it to 3,600 seconds.

### 3.3 Get current user

`GET /api/auth/me`

Returns the user associated with the supplied active session.

**Request headers**
```http
Authorization: Bearer <ACCESS_TOKEN>
```

No request body is required.

**Success — HTTP 200**
```json
{
  "success": true,
  "user": {
    "id": 123,
    "username": "sample_user",
    "name": "Sample User",
    "role": "CUSTOMER"
  }
}
```

**Other responses**
- `401 Unauthorized`: missing, invalid, expired, or revoked token.
- `500 Internal Server Error`: unexpected server/database error.

### 3.4 Logout

`POST /api/auth/logout`

Revokes the session associated with the supplied active token. The client should discard its local copy of the token after a successful response.

**Request headers**
```http
Authorization: Bearer <ACCESS_TOKEN>
```

No request body is required.

**Success — HTTP 200**
```json
{
  "success": true,
  "message": "Logged out successfully"
}
```

**Other responses**
- `401 Unauthorized`: missing token (`Authentication required`) or no active, unexpired session (`Invalid or expired session`).
- `500 Internal Server Error`: unexpected server/database error.

After successful logout, the same token should no longer work with `/api/auth/me` or the internal validation endpoint.

### 3.5 Internal token validation (for Flask/backend services)

`POST /api/internal/tokens/validate`

Allows a trusted backend service to check a user's Bearer token and retrieve the associated user profile. This is an internal service-to-service endpoint, not a public client endpoint.

**Required request headers**
```http
Authorization: Bearer <ACCESS_TOKEN>
X-Service-Key: <SERVICE_SHARED_SECRET>
```

No request body is required.

**Success — HTTP 200**
```json
{
  "success": true,
  "user": {
    "id": 123,
    "username": "sample_user",
    "name": "Sample User",
    "role": "CUSTOMER"
  }
}
```

**Other responses**
- `403 Forbidden`: missing or incorrect `X-Service-Key`.
- `401 Unauthorized`: missing, invalid, expired, or revoked Bearer token.
- `500 Internal Server Error`: unexpected server/database error.

The service key is configured on the Java server as `SERVICE_SHARED_SECRET`. A backend service must send the matching value in `X-Service-Key`. Never embed this secret in a Qt desktop application or expose it to end users.

## 4. Common integration flow

1. The Qt application sends the user's credentials to `POST /api/auth/login`.
2. The Java server returns an access token and user profile.
3. The Qt application stores the token securely for the session.
4. The Qt application sends `Authorization: Bearer <ACCESS_TOKEN>` with protected API requests.
5. A Flask service validates the token by calling the Java internal validation endpoint with both required headers.
6. The Flask service uses the returned `user` object (especially `id` and `role`) to identify the caller and apply authorization rules.
7. On logout, the Qt application calls `POST /api/auth/logout` and clears its local token.

## 5. Error response format

The server's standard error shape is:

```json
{
  "success": false,
  "message": "Description of the error"
}
```

Clients should use the HTTP status code as the primary success/failure signal and may display the `message` to the user when appropriate. Do not assume every unexpected exception will have a detailed public error message; the router returns a generic `500` response.

## 6. Implementation notes and caveats

These notes describe the supplied `AuthServer.java` implementation:

- Access tokens are generated from 32 cryptographically random bytes and encoded using URL-safe Base64 without padding.
- The database stores a SHA-256 hash of the token, not the raw token.
- Session validation requires a matching hash, `revoked_at IS NULL`, and `expires_at` later than the database's current timestamp.
- Passwords are stored as BCrypt hashes.
- Responses include `Cache-Control: no-store`.
- The server binds to `0.0.0.0` and reads its listening port from `PORT`.
- The supplied source currently comments out `System.getenv(key)` in `getConfig()`. As written, configuration is read from the `.env` file only. Restore environment-variable lookup if deployment configuration is intended to override `.env`.
- The startup log currently prints `port 8080` literally even though the listening port is configured through `PORT`.

**Important behavior to account for:** `requiredString()` trims every string field, including `password`. Thus leading/trailing whitespace in a submitted password is removed by this implementation before BCrypt hashing/checking. If passwords should preserve whitespace, adjust this helper or handle password fields separately.

**Security/deployment reminders**
- Use HTTPS outside local development.
- Keep `.env` and `SERVICE_SHARED_SECRET` out of source control and client applications.
- Restrict the internal validation endpoint to trusted backend services at the network layer; the shared service key is a prototype service-authentication mechanism, not a substitute for stronger production controls such as mTLS.
- Enforce role-based authorization in the backend that performs each operation; hiding UI controls in Qt is not authorization.
- The Java source does not document CORS behavior or rate limiting. Do not assume either is configured.

---
**Source of truth:** `AuthServer.java` supplied for this reference. This document describes the routes and behavior visible in that file; update it when the implementation changes.
