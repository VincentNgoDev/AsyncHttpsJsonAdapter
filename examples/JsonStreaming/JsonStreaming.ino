/**
 * This sketch demonstrates bounded JSON serialization in response chunks. It checks the serialization result and aborts only while the response can still be safely terminated.
 */
#include <http_parser.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <ArduinoJson.h>
#include <AsyncHttpsServer.h>
#include <AsyncHttpsJsonAdapter.h>
#include "../common/ExampleTlsCredentials.h"

namespace {
/**
 * Implements the application-owned ArduinoJson allocator using PSRAM capabilities for every document allocation.
 */
class PsramJsonAllocator final : public ArduinoJson::Allocator {
public:
    void* allocate(size_t bytes) override { return heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
    void deallocate(void* pointer) override { heap_caps_free(pointer); }
    void* reallocate(void* pointer, size_t bytes) override {
        return heap_caps_realloc(pointer, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
};

async_https::AsyncHttpsServer server;
PsramJsonAllocator allocator;

/**
 * Maps serializer errors to a plain error response before bytes are sent; after response transmission starts it aborts instead of changing representation.
 */
void reportFailure(async_https::ResponseWriter& response, async_https_json::Result result) {
    if (response.bytesSent() != 0 || response.isFinalized() || response.isFailed() || response.isCancelled()) {
        response.abort(); return;
    }
    const char* status = async_https_json::httpStatusFor(result);
    const char* text = async_https_json::errorTextFor(result);
    if (status == nullptr || text == nullptr ||
        response.setStatus(status) != async_https::Status::Ok ||
        response.setContentType("text/plain; charset=utf-8") != async_https::Status::Ok ||
        response.sendText(text) != async_https::Status::Ok) response.abort();
}

/**
 * Builds a bounded JSON array, rejects document overflow, and streams serialization in fixed-size chunks.
 */
void handleArray(const async_https::RequestView&, async_https::ResponseWriter& response,
                 JsonDocument& document, void*) {
    document.clear();
    JsonArray values = document["values"].to<JsonArray>();
    for (int value = 1; value <= 32; ++value) values.add(value);
    if (document.overflowed()) { reportFailure(response, async_https_json::Result::IncompleteJson); return; }
    async_https_json::StreamLimits limits;
    limits.maxResponseBytes = 1024;
    limits.chunkBytes = 128;
    const auto result = async_https_json::sendJsonResponse(response, document, &allocator, limits);
    if (result != async_https_json::Result::Ok) reportFailure(response, result);
}

async_https_json::JsonRoute route(&allocator, 512, 8, handleArray);
}

/**
 * Checks PSRAM and TLS allocator setup, starts the isolated AP, applies bounded server settings, and validates route/listener startup.
 */
void setup() {
    Serial.begin(115200);
    if (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) == 0) { Serial.println("PSRAM required"); return; }
    if (async_https::AsyncHttpsServer::installMbedTlsPsramAllocator() != async_https::Status::Ok) {
        Serial.println("MbedTLS PSRAM allocator setup failed"); return;
    }
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP("AsyncHttpsJsonStream", "async-https-demo")) { Serial.println("Test AP failed"); return; }
    async_https::ServerConfig config;
    config.certificatePem = kTestCertificate; config.certificatePemBytes = sizeof(kTestCertificate) - 1;
    config.privateKeyPem = kTestPrivateKey; config.privateKeyPemBytes = sizeof(kTestPrivateKey) - 1;
    config.maxOpenSockets = 4; config.workerCount = 2; config.queueDepth = 4; config.maxRoutes = 2;
    config.workerStackBytes = 6144; config.maxRequestBodyBytes = 512;
    config.maxResponseBytes = 1024; config.responseChunkBytes = 128;
    if (server.configure(config) != async_https::Status::Ok) { Serial.println("Server configuration failed"); return; }
    if (route.registerRoute(server, HTTP_POST, "/api/values") != async_https::Status::Ok) {
        Serial.println("JSON route registration failed"); return;
    }
    if (server.begin() != async_https::Status::Ok) Serial.println("Server start failed");
    else Serial.printf("Connect to the test AP and POST JSON to https://%s/api/values\n", WiFi.softAPIP().toString().c_str());
}

void loop() {}