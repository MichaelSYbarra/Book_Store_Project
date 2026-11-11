# Test Curls

## Testing Auth Java File

curl.exe -X POST http://localhost:8080/api/auth/register -H "Content-Type: application/json" -d '{"username":"john123","password":"MyPassword123!","name":"John Smith"}'

    private static Map<String, Object> readJson(
            HttpExchange exchange
    ) throws Exception {

        byte[] body = exchange.getRequestBody().readAllBytes();

        String rawBody = new String(body, StandardCharsets.UTF_8);

        System.out.println("========== RAW REQUEST BODY ==========");
        System.out.println(rawBody);
        System.out.println("======================================");

        return mapper.readValue(
                exchange.getRequestBody(),
                new TypeReference<Map<String, Object>>() {}
        );
    }
