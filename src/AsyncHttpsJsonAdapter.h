/** @file AsyncHttpsJsonAdapter.h
 * @brief Optional public ArduinoJson parsing, serialization, and route API.
 */
#pragma once

#include <AsyncHttpsServer.h>
#include <ArduinoJson.h>

#include <stddef.h>
#include <stdint.h>

namespace async_https_json {

/** @brief Result of JSON parsing, serialization, and route adaptation. */
enum class Result : uint8_t {
    Ok = 0,                /**< Operation succeeded. */
    InvalidArgument,       /**< A required pointer, limit, or argument is invalid. */
    InvalidState,          /**< Core request/response state does not permit the operation. */
    ContentTypeMissing,    /**< Request has no Content-Type header. */
    UnsupportedMediaType,  /**< Content-Type is not a supported JSON media type. */
    EmptyBody,             /**< Request contains no body bytes. */
    BodyTooLarge,          /**< Declared or received body exceeds the configured byte limit. */
    BodyLengthMismatch,    /**< Declared and received body lengths differ. */
    MalformedJson,         /**< JSON syntax is invalid. */
    IncompleteJson,        /**< JSON input ended before a complete document was parsed. */
    NestingLimit,          /**< JSON nesting exceeds the configured limit. */
    NoMemory,              /**< The caller-owned allocator could not satisfy an allocation. */
    AllocatorMismatch,     /**< JsonDocument and operation use different allocator instances. */
    TimedOut,              /**< Core request deadline expired; Core owns terminal response handling. */
    Cancelled,             /**< Request was cancelled; Core owns terminal response handling. */
    OutputTooLarge,        /**< Serialized representation exceeds the configured response bound. */
    SerializationFailed,   /**< Serialization ended inconsistently or before producing the measured output. */
    ResponseFailed,        /**< Core rejected or failed a response operation. */
};

/** @brief Independent request-body and JSON nesting limits.
 *
 * These limits do not reserve or cap a strict aggregate `JsonDocument`
 * allocation budget. The application owns and sizes the allocator.
 */
struct ParseLimits {
    // Bounds request bytes and nesting separately; neither reserves nor caps
    // a strict aggregate JsonDocument allocation budget.
    size_t maxBodyBytes; /**< Maximum accepted request body in bytes; must be non-zero. */
    uint8_t maxNesting;  /**< Maximum JSON nesting depth; must be non-zero. */
    ParseLimits() : maxBodyBytes(0), maxNesting(0) {}
};

/** @brief Independent serialized-output and temporary-chunk limits.
 *
 * These limits do not impose a strict total `JsonDocument` allocation budget.
 */
struct StreamLimits {
    // Bounds serialized output and each temporary chunk separately. These
    // values do not impose a strict total JsonDocument allocation budget.
    size_t maxResponseBytes; /**< Maximum serialized representation size in bytes; must be non-zero. */
    size_t chunkBytes;       /**< Temporary serializer chunk capacity; must be non-zero and within Core's chunk bound. */
    StreamLimits() : maxResponseBytes(0), chunkBytes(0) {}
};

/** @brief Parse the callback-scoped request body into an application-allocated JsonDocument.
 *
 * Requires the document to use the same allocator passed here. The request body
 * is borrowed only for this call. `application/json` and valid
 * application media types with a structured `+json` suffix are accepted.
 * @callgraph
 * @callergraph
 * @param request Callback-scoped Core request view.
 * @param document Destination document using `allocator`.
 * @param allocator Application-owned ArduinoJson allocator.
 * @param limits Independent body-byte and nesting limits.
 * @param parseError Optional ArduinoJson parser result output.
 * @return Detailed parse/validation result. Timeout and cancellation remain owned by Core.
 */
Result deserializeRequest(const async_https::RequestView& request,
                          JsonDocument& document,
                          ArduinoJson::Allocator* allocator,
                          const ParseLimits& limits,
                          DeserializationError* parseError = nullptr);

/** @brief Serialize a JsonDocument directly into bounded HTTP response chunks.
 *
 * The temporary output buffer is allocated and released through the supplied
 * application-owned ArduinoJson allocator. An overflowed document is rejected
 * before any bytes are sent. If serialization fails after output starts, the
 * response is aborted and cannot be replaced with another representation.
 * @callgraph
 * @callergraph
 * @param response Callback-scoped Core response writer.
 * @param document Document to serialize; it must use `allocator`.
 * @param allocator Application-owned ArduinoJson allocator.
 * @param limits Output and temporary-chunk limits.
 * @return Serialization or response result; inspect it before reporting success.
 */
Result sendJsonResponse(async_https::ResponseWriter& response,
                         const JsonDocument& document,
                         ArduinoJson::Allocator* allocator,
                         const StreamLimits& limits);

/** @brief Map a JSON adapter result to an HTTP status line.
 * @param result Adapter result to map.
 * @return NUL-terminated status line, or null for timeout/cancellation handled by Core.
 */
const char* httpStatusFor(Result result);
/** @brief Return plain-text error text for an adapter result.
 * @param result Adapter result to describe.
 * @return NUL-terminated text, or null for timeout/cancellation handled by Core.
 */
const char* errorTextFor(Result result);

/** @brief Application callback invoked after request JSON has parsed successfully.
 *
 * Callback and user context may be invoked concurrently by Core workers. The
 * `JsonDocument` and all values owned by it are valid only during this call.
 */
using JsonRequestCallback = void (*)(const async_https::RequestView& request,
                                     async_https::ResponseWriter& response,
                                     JsonDocument& document,
                                     void* userContext);

/** @brief Registers a Core route that parses JSON and dispatches a callback.
 *
 * The route object, allocator, callback code, and user context must outlive the
 * registered Core route and remain valid until the server has stopped and
 * drained. Each JsonDocument is callback-scoped; copy values needed later.
 */
class JsonRoute {
public:
    /** @brief Construct an unregistered JSON route.
     * @param allocator Application-owned ArduinoJson allocator, safe for concurrent route callbacks.
     * @param maxBodyBytes Non-zero maximum request body length.
     * @param maxNesting Non-zero ArduinoJson nesting limit.
     * @param callback Application callback for parsed documents.
     * @param userContext Borrowed callback context retained until server shutdown.
     */
    JsonRoute(ArduinoJson::Allocator* allocator,
              size_t maxBodyBytes,
              uint8_t maxNesting,
              JsonRequestCallback callback,
              void* userContext = nullptr)
        : allocator_(allocator), maxBodyBytes_(maxBodyBytes), maxNesting_(maxNesting),
          callback_(callback), userContext_(userContext), registered_(false) {}

    JsonRoute(const JsonRoute&) = delete;
    JsonRoute& operator=(const JsonRoute&) = delete;
    JsonRoute(JsonRoute&&) = delete;
    JsonRoute& operator=(JsonRoute&&) = delete;

    /** @brief Register this route once with an already-configured Core server.
     * @param server Core server that owns the route registration.
     * @param method ESP-IDF HTTP method.
     * @param uri NUL-terminated route URI copied by Core.
     * @return Core status; repeated registration or invalid settings return `InvalidArgument`.
     */
    async_https::Status registerRoute(async_https::AsyncHttpsServer& server,
                                      httpd_method_t method,
                                      const char* uri) {
        if (registered_ || allocator_ == nullptr || callback_ == nullptr ||
            maxBodyBytes_ == 0 || maxNesting_ == 0 || uri == nullptr) {
            return async_https::Status::InvalidArgument;
        }
        async_https::RouteConfig route;
        route.method = method;
        route.uri = uri;
        route.maxBodyBytes = maxBodyBytes_;
        route.callback = &JsonRoute::dispatch;
        route.userContext = this;
        const async_https::Status result = server.addRoute(route);
        if (result == async_https::Status::Ok) registered_ = true;
        return result;
    }

private:
#if defined(ASYNC_HTTPS_TEST_HOOKS)
    friend struct JsonRouteTestAccess;
#endif
    static void dispatch(const async_https::RequestView& request,
                         async_https::ResponseWriter& response,
                         void* userContext) {
        JsonRoute* self = static_cast<JsonRoute*>(userContext);
        if (self == nullptr || self->allocator_ == nullptr || self->callback_ == nullptr) {
            sendError(response, Result::InvalidArgument);
            return;
        }
        JsonDocument document(self->allocator_);
        ParseLimits limits;
        limits.maxBodyBytes = self->maxBodyBytes_;
        limits.maxNesting = self->maxNesting_;
        const Result parsed = deserializeRequest(request, document, self->allocator_, limits);
        if (parsed != Result::Ok) {
            sendError(response, parsed);
            return;
        }
        self->callback_(request, response, document, self->userContext_);
    }

    static void sendError(async_https::ResponseWriter& response, Result result) {
        if (result == Result::Cancelled || result == Result::TimedOut || response.isCancelled()) return;
        const char* status = httpStatusFor(result);
        const char* text = errorTextFor(result);
        if (status == nullptr || text == nullptr) return;
        if (response.setStatus(status) != async_https::Status::Ok ||
            response.setContentType("text/plain; charset=utf-8") != async_https::Status::Ok ||
            response.sendText(text) != async_https::Status::Ok) {
            response.abort();
        }
    }

    ArduinoJson::Allocator* allocator_;
    size_t maxBodyBytes_;
    uint8_t maxNesting_;
    JsonRequestCallback callback_;
    void* userContext_;
    bool registered_;
};

}  // namespace async_https_json

#include "AsyncHttpsJsonAdapterImpl.h"
