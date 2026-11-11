# Java Auth API — Compact Context

Source: `AuthServer.java` supplied 2026-11-11. Use this as the compact integration contract; verify against current code if implementation changes.

BASE_URL_LOCAL: `http://localhost:8080`
PREFIX: `/api`
FORMAT: JSON
TOKEN: opaque URL-safe Base64 token; 32 random bytes; lifetime 3600 seconds
AUTH_HEADER: `Authorization: Bearer <access_token>`
USER_FIELDS: `id` (number), `username` (string), `name` (string), `role` (`CUSTOMER` | `MANAGER`)
ERROR_SHAPE: `{"success":false,"message":"..."}`

## Routes

### POST `/api/auth/register`
Auth: none.
Body:
`{"username":"sample_user","password":"ExamplePassword123!","name":"Sample User"}`
201:
`{"success":true,"message":"User created successfully","user":{"id":123,"username":"sample_user","name":"Sample User","role":"CUSTOMER"}}`
400 validation/missing field; 409 duplicate username; 500 unexpected error.
Rules: username regex `[A-Za-z0-9_.-]{3,50}`; password >=12 Java chars; name <=100 chars; role always CUSTOMER (client role ignored); BCrypt cost 12.

### POST `/api/auth/login`
Auth: none.
Body:
`{"username":"sample_user","password":"ExamplePassword123!"}`
200:
`{"success":true,"access_token":"<ACCESS_TOKEN>","token_type":"Bearer","expires_in":3600,"user":{"id":123,"username":"sample_user","name":"Sample User","role":"CUSTOMER"}}`
400 invalid/missing fields; 401 invalid username/password; 500 unexpected error.
Client must retain token securely; never log it.

### GET `/api/auth/me`
Auth: `Authorization: Bearer <ACCESS_TOKEN>`.
Body: none.
200:
`{"success":true,"user":{"id":123,"username":"sample_user","name":"Sample User","role":"CUSTOMER"}}`
401 missing/invalid/expired/revoked token; 500 unexpected error.

### POST `/api/auth/logout`
Auth: `Authorization: Bearer <ACCESS_TOKEN>`.
Body: none.
200:
`{"success":true,"message":"Logged out successfully"}`
401 missing token or no active/unexpired session; 500 unexpected error.
On success, client clears local token. Token is revoked server-side.

### POST `/api/internal/tokens/validate`
Internal backend service only. Auth headers:
- `Authorization: Bearer <ACCESS_TOKEN>`
- `X-Service-Key: <SERVICE_SHARED_SECRET>`
Body: none.
200:
`{"success":true,"user":{"id":123,"username":"sample_user","name":"Sample User","role":"CUSTOMER"}}`
403 invalid/missing service key; 401 invalid/missing/expired/revoked user token; 500 unexpected error.
Never put SERVICE_SHARED_SECRET in Qt/client code. Flask/backend sends it server-to-server.

## Token/session semantics
- Login returns raw token once; DB stores SHA-256 hex hash.
- `/me`, logout, and internal validation hash the presented token before DB lookup.
- Valid session: matching token hash AND `revoked_at IS NULL` AND `expires_at > CURRENT_TIMESTAMP()`.
- Logout sets `revoked_at = CURRENT_TIMESTAMP()`.
- Responses set `Cache-Control: no-store`.
- Use HTTPS in deployed environments; enforce authorization on backend, not only in UI.

## Source-specific caveats
- `requiredString()` trims all strings, including passwords; leading/trailing password whitespace is currently stripped.
- `getConfig()` currently has `System.getenv(key)` commented out, so it reads dotenv only.
- Server binds `0.0.0.0`; port comes from `PORT`, although startup log text hardcodes `8080`.
- Internal endpoint uses shared `X-Service-Key`; network-restrict it and consider mTLS for production.
- CORS/rate limiting are not established by supplied source; do not assume configured.
