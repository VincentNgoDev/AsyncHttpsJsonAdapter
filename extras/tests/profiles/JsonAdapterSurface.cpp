#include <esp_heap_caps.h>
#include <AsyncHttpsJsonAdapter.h>

class ProbePsramAllocator final : public ArduinoJson::Allocator {
public:
    void* allocate(size_t bytes) override {
        return heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
    void deallocate(void* pointer) override { heap_caps_free(pointer); }
    void* reallocate(void* pointer, size_t bytes) override {
        return heap_caps_realloc(pointer, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
};

static void jsonAdapterCallback(const async_https::RequestView&,
                                async_https::ResponseWriter& response,
                                JsonDocument& document,
                                void*) {
    document["accepted"] = true;
    async_https_json::StreamLimits limits;
    limits.maxResponseBytes = 1024;
    limits.chunkBytes = 256;
    async_https_json::sendJsonResponse(response, document, document.allocator(), limits);
}

void jsonAdapterSurfaceProbe(async_https::AsyncHttpsServer& server,
                             ProbePsramAllocator& allocator) {
    async_https_json::JsonRoute route(&allocator, 1024, 8, jsonAdapterCallback);
    route.registerRoute(server, HTTP_POST, "/json");
    async_https::RequestView request;
    JsonDocument document(&allocator);
    async_https_json::ParseLimits parseLimits;
    parseLimits.maxBodyBytes = 1024;
    parseLimits.maxNesting = 8;
    async_https_json::deserializeRequest(request, document, &allocator, parseLimits);
    async_https::ResponseWriter* response = nullptr;
    async_https_json::StreamLimits streamLimits;
    streamLimits.maxResponseBytes = 1024;
    streamLimits.chunkBytes = 256;
    if (response != nullptr)
        async_https_json::sendJsonResponse(*response, document, &allocator, streamLimits);
}
