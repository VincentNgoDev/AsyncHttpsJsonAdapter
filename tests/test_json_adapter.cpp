#include <AsyncHttpsJsonAdapter.h>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>

class TestAllocator final : public ArduinoJson::Allocator {
public:
    void* allocate(size_t bytes) override {
        if (failNext) { failNext = false; return nullptr; }
        ++allocations;
        return std::malloc(bytes);
    }
    void deallocate(void* pointer) override {
        if (pointer != nullptr) ++frees;
        std::free(pointer);
    }
    void* reallocate(void* pointer, size_t bytes) override {
        if (failNext) { failNext = false; return nullptr; }
        ++reallocations;
        return std::realloc(pointer, bytes);
    }
    bool failNext = false;
    unsigned allocations = 0;
    unsigned reallocations = 0;
    unsigned frees = 0;
};

static bool cancel(void* context) { return *static_cast<bool*>(context); }

struct CancelAfterChunk { bool cancelled = false; };
static bool cancelAfterChunk(void* context) {
    return static_cast<CancelAfterChunk*>(context)->cancelled;
}
static void setCancelledAfterChunk(httpd_req_t*, void* context) {
    static_cast<CancelAfterChunk*>(context)->cancelled = true;
}

static bool routeCallbackCalled = false;
static void routeCallback(const async_https::RequestView&,
                          async_https::ResponseWriter& response,
                          JsonDocument& document, void*) {
    routeCallbackCalled = true;
    if (document["value"].as<int>() != 7) return;
    response.setStatus("200 OK");
    response.setContentType("application/json");
    response.sendText("{\"ok\":true}");
}

namespace async_https_json {
struct JsonRouteTestAccess {
    static void dispatch(const async_https::RequestView& request,
                         async_https::ResponseWriter& response, void* context) {
        JsonRoute::dispatch(request, response, context);
    }
};
}

static void bindRequest(httpd_req_t& raw,
                        async_https::RequestView& view,
                        const char* body,
                        size_t bodyBytes,
                        bool (*cancelled)(void*) = nullptr,
                        void* cancellationContext = nullptr) {
    view.contentLength = bodyBytes;
    view.deadlineAtMs = millis() + 5000;
    view.bindRequest(&raw, 512, cancelled, cancellationContext, nullptr, nullptr,
                     "/json", reinterpret_cast<const uint8_t*>(body), bodyBytes);
}

static async_https_json::Result parse(httpd_req_t& raw,
                                     async_https::RequestView& request,
                                     JsonDocument& document,
                                     ArduinoJson::Allocator* allocator,
                                     size_t maxBytes = 128,
                                     uint8_t nesting = 8,
                                     DeserializationError* parseError = nullptr) {
    (void)raw;
    async_https_json::ParseLimits limits;
    limits.maxBodyBytes = maxBytes;
    limits.maxNesting = nesting;
    return async_https_json::deserializeRequest(request, document, allocator, limits, parseError);
}

int main() {
    using async_https_json::Result;
    TestAllocator allocator;

    assert(async_https_json::detail::isJsonMediaType("application/json"));
    assert(async_https_json::detail::isJsonMediaType(" Application/Problem+JSON ; charset=utf-8 "));
    assert(async_https_json::detail::isJsonMediaType("application/vnd.demo+json; note=\"a;b\""));
    assert(!async_https_json::detail::isJsonMediaType("application"));
    assert(!async_https_json::detail::isJsonMediaType("application/"));
    assert(!async_https_json::detail::isJsonMediaType("application//json"));
    assert(!async_https_json::detail::isJsonMediaType("application/json trailing"));
    assert(!async_https_json::detail::isJsonMediaType("application/json; charset"));
    assert(!async_https_json::detail::isJsonMediaType("application/json; =utf-8"));
    assert(!async_https_json::detail::isJsonMediaType("application/bad name+json"));
    assert(!async_https_json::detail::isJsonMediaType("application/json, text/plain"));

    {
        httpd_req_t raw; raw.contentType = "Application/JSON; charset=utf-8";
        async_https::RequestView request; bindRequest(raw, request, "{\"value\":42}", 12);
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::Ok);
        assert(document["value"].as<int>() == 42);
    }
    {
        httpd_req_t raw; raw.contentType = "application/problem+json; charset=utf-8";
        async_https::RequestView request; bindRequest(raw, request, "{\"ok\":true}", 11);
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::Ok);
    }
    {
        httpd_req_t raw;
        async_https::RequestView request; bindRequest(raw, request, "{}", 2);
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::ContentTypeMissing);
    }
    {
        httpd_req_t raw; raw.contentType = "text/plain";
        async_https::RequestView request; bindRequest(raw, request, "{}", 2);
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::UnsupportedMediaType);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "", 0);
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::EmptyBody);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{\"a\":1}", 7);
        request.contentLength = 8;
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::BodyLengthMismatch);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{\"a\":1}", 7);
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator, 4) == Result::BodyTooLarge);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{\"a\":", 6);
        JsonDocument document(&allocator); DeserializationError error;
        assert(parse(raw, request, document, &allocator, 128, 8, &error) == Result::IncompleteJson);
        assert(error == DeserializationError::IncompleteInput);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{]", 2);
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::MalformedJson);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        const char* body = "{\"a\":{\"b\":{\"c\":1}}}";
        async_https::RequestView request; bindRequest(raw, request, body, std::strlen(body));
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator, 128, 2) == Result::NestingLimit);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{\"a\":1}", 7);
        JsonDocument document(&allocator); DeserializationError error;
        allocator.failNext = true;
        assert(parse(raw, request, document, &allocator, 128, 8, &error) == Result::NoMemory);
        assert(error == DeserializationError::NoMemory);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{}", 2);
        TestAllocator other;
        JsonDocument document(&other);
        assert(parse(raw, request, document, &allocator) == Result::AllocatorMismatch);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        bool cancelled = true;
        async_https::RequestView request; bindRequest(raw, request, "{}", 2, cancel, &cancelled);
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::Cancelled);
    }
    {
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{}", 2);
        request.deadlineAtMs = 0;
        JsonDocument document(&allocator);
        assert(parse(raw, request, document, &allocator) == Result::TimedOut);
    }
    {
        JsonDocument document(&allocator);
        document["value"] = 42;
        document["label"] = "chunked";
        httpd_req_t raw;
        async_https::ResponseWriter response(&raw, 128, 8);
        async_https_json::StreamLimits limits; limits.maxResponseBytes = 128; limits.chunkBytes = 8;
        assert(async_https_json::sendJsonResponse(response, document, &allocator, limits) == Result::Ok);
        assert(raw.responseBody == "{\"value\":42,\"label\":\"chunked\"}");
        assert(response.isFinalized() && !response.isFailed());
    }
    {
        JsonDocument document(&allocator);
        allocator.failNext = true;
        document["payload"] = "allocation must fail and mark document overflowed";
        assert(document.overflowed());
        httpd_req_t raw;
        async_https::ResponseWriter response(&raw, 128, 16);
        async_https_json::StreamLimits limits; limits.maxResponseBytes = 128; limits.chunkBytes = 16;
        assert(async_https_json::sendJsonResponse(response, document, &allocator, limits) == Result::NoMemory);
        assert(raw.responseCalls.load() == 0);
        assert(response.bytesSent() == 0 && !response.isFinalized());
    }
    {
        JsonDocument document(&allocator); document["payload"] = "too long";
        httpd_req_t raw;
        async_https::ResponseWriter response(&raw, 8, 4);
        async_https_json::StreamLimits limits; limits.maxResponseBytes = 8; limits.chunkBytes = 4;
        assert(async_https_json::sendJsonResponse(response, document, &allocator, limits) == Result::OutputTooLarge);
        assert(raw.responseCalls.load() == 0);
    }
    {
        JsonDocument document(&allocator); document["ok"] = true;
        httpd_req_t raw;
        async_https::ResponseWriter response(&raw, 128, 16);
        async_https_json::StreamLimits limits; limits.maxResponseBytes = 128; limits.chunkBytes = 16;
        allocator.failNext = true;
        assert(async_https_json::sendJsonResponse(response, document, &allocator, limits) == Result::NoMemory);
        assert(raw.responseCalls.load() == 0);
    }
    {
        JsonDocument document(&allocator); document["ok"] = true;
        httpd_req_t raw; raw.failResponseChunks = true;
        async_https::ResponseWriter response(&raw, 128, 16);
        async_https_json::StreamLimits limits; limits.maxResponseBytes = 128; limits.chunkBytes = 16;
        assert(async_https_json::sendJsonResponse(response, document, &allocator, limits) == Result::ResponseFailed);
        assert(response.isFailed());
        assert(raw.responseCalls.load() == 2); // content type plus failed chunk; no success terminator
    }
    {
        JsonDocument document(&allocator); document["payload"] = "this body crosses the first response chunk";
        httpd_req_t raw;
        CancelAfterChunk state;
        raw.afterResponseChunk = setCancelledAfterChunk;
        raw.afterResponseChunkContext = &state;
        async_https::ResponseWriter response(&raw, 256, 8, cancelAfterChunk, &state);
        async_https_json::StreamLimits limits; limits.maxResponseBytes = 256; limits.chunkBytes = 8;
        assert(async_https_json::sendJsonResponse(response, document, &allocator, limits) == Result::Cancelled);
        assert(response.bytesSent() == 8);
        assert(response.isFailed() && !response.isFinalized());
        assert(raw.responseCalls.load() == 2); // Content-Type and one data chunk only.
    }
    {
        async_https_json::JsonRoute route(&allocator, 128, 8, routeCallback);
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{\"value\":7}", 11);
        async_https::ResponseWriter response(&raw, 128, 64);
        routeCallbackCalled = false;
        async_https_json::JsonRouteTestAccess::dispatch(request, response, &route);
        assert(routeCallbackCalled);
        assert(response.isFinalized());
        assert(raw.responseBody == "{\"ok\":true}");
    }
    {
        async_https_json::JsonRoute route(&allocator, 128, 8, routeCallback);
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{\"value\":7}", 11);
        request.deadlineAtMs = 0;
        async_https::ResponseWriter response(&raw, 128, 64);
        routeCallbackCalled = false;
        async_https_json::JsonRouteTestAccess::dispatch(request, response, &route);
        assert(!routeCallbackCalled);
        assert(raw.responseCalls.load() == 0);
        assert(!response.isFinalized());
    }
    {
        async_https_json::JsonRoute route(&allocator, 128, 8, routeCallback);
        httpd_req_t raw; raw.contentType = "application/json";
        async_https::RequestView request; bindRequest(raw, request, "{\"value\":7}", 11);
        async_https::ResponseWriter response(&raw, 128, 64);
        allocator.failNext = true;
        async_https_json::JsonRouteTestAccess::dispatch(request, response, &route);
        assert(raw.responseStatus == "503 Service Unavailable");
        assert(raw.responseType == "text/plain; charset=utf-8");
        assert(raw.responseBody == "JSON memory unavailable");
        assert(!routeCallbackCalled);
    }
    assert(async_https_json::httpStatusFor(Result::NestingLimit) != nullptr);
    assert(async_https_json::httpStatusFor(Result::Cancelled) == nullptr);
    assert(async_https_json::httpStatusFor(Result::TimedOut) == nullptr);
    assert(async_https_json::errorTextFor(Result::TimedOut) == nullptr);
    assert(async_https_json::errorTextFor(Result::Cancelled) == nullptr);
    std::cout << "AsyncHttpsJsonAdapter bounded parse, allocator, error and chunk streaming: PASS\n";
    return 0;
}
