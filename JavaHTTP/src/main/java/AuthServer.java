//package JavaHTTP;

import com.sun.net.httpserver.HttpServer;
import com.sun.net.httpserver.HttpExchange;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.core.type.TypeReference;

import org.mindrot.jbcrypt.BCrypt;

import java.net.InetSocketAddress;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;
import java.security.MessageDigest;
import java.util.Base64;
import java.util.HexFormat;
import java.util.Map;
import java.util.concurrent.Executors;
import java.time.Instant;
import java.sql.*;

import io.github.cdimascio.dotenv.Dotenv;

public class AuthServer {

    private static final ObjectMapper mapper =
            new ObjectMapper();

    private static final SecureRandom random =
            new SecureRandom();

    private static final Dotenv dotenv = Dotenv.configure()
        .directory("./JavaHTTP")
        .filename(".env")
        .ignoreIfMissing()
        .load();

    private static final int TOKEN_LIFETIME = 3600;

    private static String getConfig(String key) {

        // First check system environment variables.
        //String value = System.getenv(key);
        String value = null;

        // If not found, check the .env file.
        if (value == null) {
                value = dotenv.get(key);
        }

        return value;
        }


    // Database configuration from environment variables
    private static final String DB_URL =
            getConfig("DB_URL");

    private static final String DB_USER =
            getConfig("DB_USER");

    private static final String DB_PASSWORD =
            getConfig("DB_PASSWORD");

    private static final String SERVICE_SECRET =
            getConfig("SERVICE_SHARED_SECRET");



    public static void main(String[] args) throws Exception {

        HttpServer server = HttpServer.create(
                new InetSocketAddress(
                        "0.0.0.0",
                        Integer.parseInt(
                                getConfig("PORT")
                        )
                ),
                0
        );

        // All requests go through our router
        server.createContext("/", AuthServer::handleRequest);

        server.setExecutor(
                Executors.newFixedThreadPool(10)
        );

        server.start();

        System.out.println(
                "Authentication server running on port 8080"
        );
    }


    // --------------------------------------------------
    // REQUEST ROUTER
    // --------------------------------------------------

    private static void handleRequest(
            HttpExchange exchange
    ) {

        try {

            String path = exchange.getRequestURI().getPath();
            String method = exchange.getRequestMethod();

            if (path.equals("/api/auth/register")
                    && method.equals("POST")) {

                register(exchange);

            } else if (path.equals("/api/auth/login")
                    && method.equals("POST")) {

                login(exchange);

            } else if (path.equals("/api/auth/logout")
                    && method.equals("POST")) {

                logout(exchange);

            } else if (path.equals("/api/auth/me")
                    && method.equals("GET")) {

                getCurrentUser(exchange);

            } else if (path.equals(
                    "/api/internal/tokens/validate")
                    && method.equals("POST")) {

                validateToken(exchange);

            } else {

                send(exchange, 404, Map.of(
                        "success", false,
                        "message", "Endpoint not found"
                ));

            }

        } catch (IllegalArgumentException e) {

            sendSafely(exchange, 400, Map.of(
                    "success", false,
                    "message", e.getMessage()
            ));

        } catch (Exception e) {

            e.printStackTrace();

            sendSafely(exchange, 500, Map.of(
                    "success", false,
                    "message", "Internal server error"
            ));

        } finally {

            exchange.close();

        }
    }


    // --------------------------------------------------
    // DATABASE CONNECTION
    // --------------------------------------------------

    private static Connection getConnection() throws SQLException {

        String url = getConfig("DB_URL");
        String user = getConfig("DB_USER");
        String password = getConfig("DB_PASSWORD");

        if (url == null || user == null || password == null) {
                throw new SQLException(
                "Missing database configuration. Check your .env file."
                );
        }

        return DriverManager.getConnection(url, user, password);
     }


    // --------------------------------------------------
    // REGISTER USER
    // --------------------------------------------------

    private static void register(
            HttpExchange exchange
    ) throws Exception {

        Map<String, Object> data = readJson(exchange);

        String username = requiredString(data, "username");
        String password = requiredString(data, "password");
        String name = requiredString(data, "name");

        if (!username.matches("[A-Za-z0-9_.-]{3,50}")) {
            throw new IllegalArgumentException(
                    "Username must be 3-50 valid characters"
            );
        }

        if (password.length() < 12) {
            throw new IllegalArgumentException(
                    "Password must be at least 12 characters"
            );
        }

        if (name.length() > 100) {
            throw new IllegalArgumentException(
                    "Name is too long"
            );
        }

        // Hash password using BCrypt
        String passwordHash = BCrypt.hashpw(
                password,
                BCrypt.gensalt(12)
        );

        String sql =
                "INSERT INTO Users " +
                "(username, password_hash, name, role) " +
                "VALUES (?, ?, ?, 'CUSTOMER')";

        try (Connection conn = getConnection();
             PreparedStatement stmt =
                     conn.prepareStatement(
                             sql,
                             Statement.RETURN_GENERATED_KEYS
                     )) {

            stmt.setString(1, username);
            stmt.setString(2, passwordHash);
            stmt.setString(3, name);

            stmt.executeUpdate();

            ResultSet keys = stmt.getGeneratedKeys();

            keys.next();

            long id = keys.getLong(1);

            send(exchange, 201, Map.of(
                    "success", true,
                    "message", "User created successfully",
                    "user", Map.of(
                            "id", id,
                            "username", username,
                            "name", name,
                            "role", "CUSTOMER"
                    )
            ));

        } catch (SQLException e) {

            if ("23000".equals(e.getSQLState())) {

                send(exchange, 409, Map.of(
                        "success", false,
                        "message", "Username already exists"
                ));

            } else {

                throw e;

            }
        }
    }


    // --------------------------------------------------
    // LOGIN
    // --------------------------------------------------

    private static void login(
            HttpExchange exchange
    ) throws Exception {

        Map<String, Object> data = readJson(exchange);

        String username = requiredString(data, "username");
        String password = requiredString(data, "password");

        String sql =
                "SELECT id, username, password_hash, name, role " +
                "FROM Users WHERE username = ?";

        try (Connection conn = getConnection();
             PreparedStatement stmt =
                     conn.prepareStatement(sql)) {

            stmt.setString(1, username);

            ResultSet rs = stmt.executeQuery();

            if (!rs.next()) {

                send(exchange, 401, Map.of(
                        "success", false,
                        "message", "Invalid username or password"
                ));

                return;
            }

            String passwordHash =
                    rs.getString("password_hash");

            if (!BCrypt.checkpw(password, passwordHash)) {

                send(exchange, 401, Map.of(
                        "success", false,
                        "message", "Invalid username or password"
                ));

                return;
            }

            long userId = rs.getLong("id");

            String name = rs.getString("name");

            String role = rs.getString("role");

            // Generate secure random token
            byte[] tokenBytes = new byte[32];

            random.nextBytes(tokenBytes);

            String token = Base64.getUrlEncoder()
                    .withoutPadding()
                    .encodeToString(tokenBytes);

            // Store only the token hash
            String tokenHash = hashToken(token);

            Timestamp expiresAt = Timestamp.from(
                    Instant.now().plusSeconds(TOKEN_LIFETIME)
            );

            String insertSession =
                    "INSERT INTO Sessions " +
                    "(token_hash, user_id, expires_at) " +
                    "VALUES (?, ?, ?)";

            try (PreparedStatement sessionStmt =
                         conn.prepareStatement(insertSession)) {

                sessionStmt.setString(1, tokenHash);
                sessionStmt.setLong(2, userId);
                sessionStmt.setTimestamp(3, expiresAt);

                sessionStmt.executeUpdate();
            }

            send(exchange, 200, Map.of(
                    "success", true,
                    "access_token", token,
                    "token_type", "Bearer",
                    "expires_in", TOKEN_LIFETIME,
                    "user", Map.of(
                            "id", userId,
                            "username", username,
                            "name", name,
                            "role", role
                    )
            ));
        }
    }


    // --------------------------------------------------
    // LOGOUT
    // --------------------------------------------------

    private static void logout(
            HttpExchange exchange
    ) throws Exception {

        String token = getBearerToken(exchange);

        if (token == null) {

            send(exchange, 401, Map.of(
                    "success", false,
                    "message", "Authentication required"
            ));

            return;
        }

        String sql =
                "UPDATE Sessions " +
                "SET revoked_at = CURRENT_TIMESTAMP() " +
                "WHERE token_hash = ? " +
                "AND revoked_at IS NULL " +
                "AND expires_at > CURRENT_TIMESTAMP()";

        try (Connection conn = getConnection();
             PreparedStatement stmt =
                     conn.prepareStatement(sql)) {

            stmt.setString(1, hashToken(token));

            int updated = stmt.executeUpdate();

            if (updated == 0) {

                send(exchange, 401, Map.of(
                        "success", false,
                        "message", "Invalid or expired session"
                ));

                return;
            }

            send(exchange, 200, Map.of(
                    "success", true,
                    "message", "Logged out successfully"
            ));
        }
    }


    // --------------------------------------------------
    // CURRENT USER
    // --------------------------------------------------

    private static void getCurrentUser(
            HttpExchange exchange
    ) throws Exception {

        String token = getBearerToken(exchange);

        Map<String, Object> user = findUserByToken(token);

        if (user == null) {

            send(exchange, 401, Map.of(
                    "success", false,
                    "message", "Invalid or expired token"
            ));

            return;
        }

        send(exchange, 200, Map.of(
                "success", true,
                "user", user
        ));
    }


    // --------------------------------------------------
    // TOKEN VALIDATION FOR FLASK
    // --------------------------------------------------

    private static void validateToken(
            HttpExchange exchange
    ) throws Exception {

        String suppliedSecret =
                exchange.getRequestHeaders().getFirst(
                        "X-Service-Key"
                );

        if (!constantTimeEquals(
                suppliedSecret, SERVICE_SECRET)) {

            send(exchange, 403, Map.of(
                    "success", false,
                    "message", "Service authentication failed"
            ));

            return;
        }

        String token = getBearerToken(exchange);

        Map<String, Object> user = findUserByToken(token);

        if (user == null) {

            send(exchange, 401, Map.of(
                    "success", false,
                    "message", "Invalid or expired token"
            ));

            return;
        }

        send(exchange, 200, Map.of(
                "success", true,
                "user", user
        ));
    }


    // --------------------------------------------------
    // FIND USER THROUGH SESSION TOKEN
    // --------------------------------------------------

    private static Map<String, Object> findUserByToken(
            String token
    ) throws SQLException {

        if (token == null || token.isBlank()) {
            return null;
        }

        String sql =
                "SELECT u.id, u.username, u.name, u.role " +
                "FROM Sessions s " +
                "JOIN Users u ON s.user_id = u.id " +
                "WHERE s.token_hash = ? " +
                "AND s.revoked_at IS NULL " +
                "AND s.expires_at > CURRENT_TIMESTAMP()";

        try (Connection conn = getConnection();
             PreparedStatement stmt =
                     conn.prepareStatement(sql)) {

            stmt.setString(1, hashToken(token));

            ResultSet rs = stmt.executeQuery();

            if (!rs.next()) {
                return null;
            }

            return Map.of(
                    "id", rs.getLong("id"),
                    "username", rs.getString("username"),
                    "name", rs.getString("name"),
                    "role", rs.getString("role")
            );
        }
    }


    // --------------------------------------------------
    // TOKEN UTILITIES
    // --------------------------------------------------

    private static String hashToken(String token) {

        try {

            MessageDigest digest =
                    MessageDigest.getInstance("SHA-256");

            byte[] hash = digest.digest(
                    token.getBytes(StandardCharsets.UTF_8)
            );

            return HexFormat.of().formatHex(hash);

        } catch (Exception e) {

            throw new RuntimeException(e);

        }
    }


    private static String getBearerToken(
            HttpExchange exchange
    ) {

        String header = exchange.getRequestHeaders()
                .getFirst("Authorization");

        if (header == null ||
                !header.startsWith("Bearer ")) {

            return null;
        }

        return header.substring(7).trim();
    }


    private static boolean constantTimeEquals(
            String a, String b
    ) {

        if (a == null || b == null) {
            return false;
        }

        return MessageDigest.isEqual(
                a.getBytes(StandardCharsets.UTF_8),
                b.getBytes(StandardCharsets.UTF_8)
        );
    }


    // --------------------------------------------------
    // JSON UTILITIES
    // --------------------------------------------------

    private static Map<String, Object> readJson(
            HttpExchange exchange
    ) throws Exception {

        return mapper.readValue(
                exchange.getRequestBody(),
                new TypeReference<Map<String, Object>>() {}
        );
    }


    private static String requiredString(
            Map<String, Object> data,
            String key
    ) {

        Object value = data.get(key);

        if (!(value instanceof String) ||
                ((String) value).isBlank()) {

            throw new IllegalArgumentException(
                    "Missing or invalid field: " + key
            );
        }

        return ((String) value).trim();
    }


    private static void send(
            HttpExchange exchange,
            int status,
            Map<String, Object> response
    ) throws Exception {

        byte[] json = mapper.writeValueAsBytes(response);

        exchange.getResponseHeaders().set(
                "Content-Type",
                "application/json; charset=UTF-8"
        );

        exchange.getResponseHeaders().set(
                "Cache-Control",
                "no-store"
        );

        exchange.sendResponseHeaders(status, json.length);

        exchange.getResponseBody().write(json);
    }


    private static void sendSafely(
            HttpExchange exchange,
            int status,
            Map<String, Object> response
    ) {

        try {

            send(exchange, status, response);

        } catch (Exception ignored) {

            // Connection may already be closed.

        }
    }
}
