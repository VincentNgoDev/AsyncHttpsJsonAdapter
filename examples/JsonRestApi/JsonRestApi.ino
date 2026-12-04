/**
 * This sketch demonstrates bounded JSON request parsing and response serialization through the optional adapter. It checks validation, serialization, and response-state results, and keeps allocation ownership with the application.
 */
#include <http_parser.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <AsyncHttpsServer.h>
#include <AsyncHttpsJsonAdapter.h>
#include "../common/ExampleTlsCredentials.h"

/**
 * This example uses a self-signed test certificate and an isolated Wi-Fi AP.
 * Replace the certificate before any non-test deployment.
 */
/**
 * Implements the application-owned ArduinoJson allocator using only PSRAM-capable allocations.
 */
class PsramJsonAllocator final : public ArduinoJson::Allocator {
public:
    void* allocate(size_t bytes) override {
        return heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
    void deallocate(void* pointer) override { heap_caps_free(pointer); }
    void* reallocate(void* pointer, size_t bytes) override {
        return heap_caps_realloc(pointer, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
};

namespace {
async_https::AsyncHttpsServer server;
PsramJsonAllocator jsonAllocator;

/**
 * Maps serialization failure to a plain error only before transmission begins; otherwise aborts to avoid changing an already-started response.
 */
void reportSerializationFailure(async_https::ResponseWriter& response,
                               async_https_json::Result result) {
    if (response.bytesSent() != 0 || response.isFinalized() || response.isFailed() ||
        response.isCancelled()) {
        response.abort();
        return;
    }
    const char* status = async_https_json::httpStatusFor(result);
    const char* text = async_https_json::errorTextFor(result);
    if (status == nullptr || text == nullptr) return;
    if (response.setStatus(status) != async_https::Status::Ok ||
        response.setContentType("text/plain; charset=utf-8") != async_https::Status::Ok ||
        response.sendText(text) != async_https::Status::Ok) {
        response.abort();
    }
}

/**
 * Reads the bounded parsed request document, builds the response document, and checks serializer status before returning.
 */
void handleJson(const async_https::RequestView&,
                async_https::ResponseWriter& response,
                JsonDocument& document,
                void*) {
    const bool enabled = document["enabled"] | false;
    document.clear();
    document["accepted"] = true;
    document["enabled"] = enabled;
    async_https_json::StreamLimits limits;
    limits.maxResponseBytes = 1024;
    limits.chunkBytes = 256;
    const async_https_json::Result result =
        async_https_json::sendJsonResponse(response, document, &jsonAllocator, limits);
    if (result != async_https_json::Result::Ok) reportSerializationFailure(response, result);
}

async_https_json::JsonRoute jsonRoute(&jsonAllocator, 1024, 8, handleJson);
}

/**
 * Starts the protected test AP after confirming PSRAM and installing the TLS allocator.
 * Then configures HTTPS, registers the JSON route, and checks listener startup.
 */
void setup() {
    Serial.begin(115200);
    if (psramFound()) psramInit();
    if (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) == 0) { Serial.println("PSRAM required"); return; }
    if (async_https::AsyncHttpsServer::installMbedTlsPsramAllocator() != async_https::Status::Ok) return;

    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP("AsyncHttpsJsonDemo", "async-https-demo")) return;

    async_https::ServerConfig config;
    config.certificatePem = kTestCertificate;
    config.certificatePemBytes = sizeof(kTestCertificate) - 1;
    config.privateKeyPem = kTestPrivateKey;
    config.privateKeyPemBytes = sizeof(kTestPrivateKey) - 1;
    config.maxRequestBodyBytes = 1024;
    config.maxResponseBytes = 1024;
    config.responseChunkBytes = 256;
    if (server.configure(config) != async_https::Status::Ok) return;
    if (jsonRoute.registerRoute(server, HTTP_POST, "/api/echo") != async_https::Status::Ok) return;
    const async_https::Status started = server.begin();
    if (started != async_https::Status::Ok) Serial.printf("Server start failed: status=%u\n", static_cast<unsigned>(started));
    else Serial.printf("Connect to the test AP and POST JSON to https://%s/api/echo\n", WiFi.softAPIP().toString().c_str());
}

void loop() {}
