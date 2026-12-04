/** @file AsyncHttpsJsonAdapterImpl.h
 * @brief Inline implementation details for the public JSON adapter API.
 */
#pragma once

#include <string.h>

namespace async_https_json {
namespace detail {

inline char asciiLower(char value) {
    return value >= 'A' && value <= 'Z' ? static_cast<char>(value + ('a' - 'A')) : value;
}

inline bool equalsIgnoreCase(const char* left, const char* right) {
    while (*left != '\0' && *right != '\0') {
        if (asciiLower(*left) != asciiLower(*right)) return false;
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

inline bool equalsRangeIgnoreCase(const char* left, const char* right, size_t bytes) {
    for (size_t i = 0; i < bytes; ++i) if (asciiLower(left[i]) != asciiLower(right[i])) return false;
    return true;
}

inline bool isTokenChar(unsigned char value) {
    if ((value >= '0' && value <= '9') || (value >= 'A' && value <= 'Z') ||
        (value >= 'a' && value <= 'z')) return true;
    switch (value) {
        case '!': case '#': case '$': case '%': case '&': case '\'': case '*':
        case '+': case '-': case '.': case '^': case '_': case '`': case '|': case '~':
            return true;
        default: return false;
    }
}

inline void skipOws(const char*& cursor) {
    while (*cursor == ' ' || *cursor == '\t') ++cursor;
}

inline bool consumeToken(const char*& cursor, const char** start, size_t* bytes) {
    *start = cursor;
    while (isTokenChar(static_cast<unsigned char>(*cursor))) ++cursor;
    *bytes = static_cast<size_t>(cursor - *start);
    return *bytes != 0;
}

inline bool consumeQuotedString(const char*& cursor) {
    if (*cursor != '"') return false;
    ++cursor;
    while (*cursor != '\0') {
        const unsigned char value = static_cast<unsigned char>(*cursor++);
        if (value == '"') return true;
        if (value == '\\') {
            const unsigned char escaped = static_cast<unsigned char>(*cursor++);
            if (escaped == '\0' || escaped == '\r' || escaped == '\n' ||
                (escaped < 0x20 && escaped != '\t') || escaped == 0x7f) return false;
        } else if (value == '\r' || value == '\n' ||
                   (value < 0x20 && value != '\t') || value == 0x7f) {
            return false;
        }
    }
    return false;
}

inline bool isJsonMediaType(const char* value) {
    if (value == nullptr) return false;
    const char* cursor = value;
    skipOws(cursor);
    const char* type = nullptr;
    size_t typeBytes = 0;
    if (!consumeToken(cursor, &type, &typeBytes) || *cursor++ != '/' ||
        typeBytes != sizeof("application") - 1 ||
        !equalsRangeIgnoreCase(type, "application", sizeof("application") - 1)) return false;
    const char* subtype = nullptr;
    size_t subtypeBytes = 0;
    if (!consumeToken(cursor, &subtype, &subtypeBytes)) return false;
    const bool exactJson = subtypeBytes == sizeof("json") - 1 &&
        equalsRangeIgnoreCase(subtype, "json", sizeof("json") - 1);
    const bool jsonSuffix = subtypeBytes > sizeof("+json") - 1 &&
        equalsRangeIgnoreCase(subtype + subtypeBytes - (sizeof("+json") - 1),
                              "+json", sizeof("+json") - 1);
    if (!exactJson && !jsonSuffix) return false;
    skipOws(cursor);
    while (*cursor == ';') {
        ++cursor;
        skipOws(cursor);
        const char* parameter = nullptr;
        size_t parameterBytes = 0;
        if (!consumeToken(cursor, &parameter, &parameterBytes)) return false;
        (void)parameter;
        (void)parameterBytes;
        skipOws(cursor);
        if (*cursor++ != '=') return false;
        skipOws(cursor);
        if (*cursor == '"') {
            if (!consumeQuotedString(cursor)) return false;
        } else {
            const char* parameterValue = nullptr;
            size_t parameterValueBytes = 0;
            if (!consumeToken(cursor, &parameterValue, &parameterValueBytes)) return false;
        }
        skipOws(cursor);
    }
    return *cursor == '\0';
}
inline bool cancelledOrExpired(const async_https::RequestView& request) {
    return request.isCancelled() || request.deadlineReached();
}

inline Result requestTermination(const async_https::RequestView& request) {
    return request.deadlineReached() ? Result::TimedOut : Result::Cancelled;
}

inline Result mapParseError(DeserializationError error) {
    switch (error.code()) {
        case DeserializationError::Ok: return Result::Ok;
        case DeserializationError::EmptyInput: return Result::EmptyBody;
        case DeserializationError::IncompleteInput: return Result::IncompleteJson;
        case DeserializationError::NoMemory: return Result::NoMemory;
        case DeserializationError::TooDeep: return Result::NestingLimit;
        case DeserializationError::InvalidInput:
        default: return Result::MalformedJson;
    }
}

inline Result mapWriteResult(async_https::Status status) {
    if (status == async_https::Status::Ok) return Result::Ok;
    if (status == async_https::Status::Cancelled) return Result::Cancelled;
    if (status == async_https::Status::NoMemory) return Result::NoMemory;
    return Result::ResponseFailed;
}

class AllocatorBuffer {
public:
    AllocatorBuffer(ArduinoJson::Allocator* allocator, size_t bytes)
        : allocator_(allocator), data_(allocator == nullptr ? nullptr :
                                      static_cast<uint8_t*>(allocator->allocate(bytes))) {}
    ~AllocatorBuffer() { if (data_ != nullptr) allocator_->deallocate(data_); }
    uint8_t* data() const { return data_; }
    AllocatorBuffer(const AllocatorBuffer&) = delete;
    AllocatorBuffer& operator=(const AllocatorBuffer&) = delete;
private:
    ArduinoJson::Allocator* allocator_;
    uint8_t* data_;
};

class ResponseChunkWriter {
public:
    ResponseChunkWriter(async_https::ResponseWriter& response,
                        uint8_t* buffer,
                        size_t capacity,
                        size_t maxBytes)
        : response_(response), buffer_(buffer), capacity_(capacity), maxBytes_(maxBytes),
          buffered_(0), accepted_(0), result_(Result::Ok) {}

    size_t write(uint8_t value) {
        return write(&value, 1);
    }

    size_t write(const uint8_t* data, size_t bytes) {
        if (result_ != Result::Ok || (data == nullptr && bytes != 0)) return 0;
        if (response_.isCancelled()) { result_ = Result::Cancelled; return 0; }
        if (bytes > maxBytes_ - accepted_) { result_ = Result::OutputTooLarge; return 0; }
        size_t consumed = 0;
        while (consumed < bytes) {
            const size_t available = capacity_ - buffered_;
            const size_t remaining = bytes - consumed;
            const size_t copied = available < remaining ? available : remaining;
            memcpy(buffer_ + buffered_, data + consumed, copied);
            buffered_ += copied;
            consumed += copied;
            accepted_ += copied;
            if (buffered_ == capacity_ && flush() != Result::Ok) return 0;
        }
        return bytes;
    }

    Result flush() {
        if (result_ != Result::Ok) return result_;
        if (buffered_ == 0) return Result::Ok;
        result_ = mapWriteResult(response_.sendChunk(buffer_, buffered_));
        if (result_ == Result::Ok) buffered_ = 0;
        return result_;
    }

    Result result() const { return result_; }
    size_t accepted() const { return accepted_; }
private:
    async_https::ResponseWriter& response_;
    uint8_t* buffer_;
    size_t capacity_;
    size_t maxBytes_;
    size_t buffered_;
    size_t accepted_;
    Result result_;
};

}  // namespace detail

inline Result deserializeRequest(const async_https::RequestView& request,
                                 JsonDocument& document,
                                 ArduinoJson::Allocator* allocator,
                                 const ParseLimits& limits,
                                 DeserializationError* parseError) {
    if (parseError != nullptr) *parseError = DeserializationError(DeserializationError::Ok);
    if (allocator == nullptr || limits.maxBodyBytes == 0 || limits.maxNesting == 0) return Result::InvalidArgument;
    if (document.allocator() != allocator) return Result::AllocatorMismatch;
    if (detail::cancelledOrExpired(request)) return detail::requestTermination(request);
    if (request.contentLength == 0 || request.bodyBytes() == 0 || request.body() == nullptr) return Result::EmptyBody;
    if (request.contentLength > limits.maxBodyBytes || request.bodyBytes() > limits.maxBodyBytes)
        return Result::BodyTooLarge;
    if (request.contentLength != request.bodyBytes()) return Result::BodyLengthMismatch;

    char contentType[128] = {};
    const async_https::Status headerResult = request.copyHeaderValue("Content-Type", contentType, sizeof(contentType));
    if (headerResult == async_https::Status::NotFound) return Result::ContentTypeMissing;
    if (headerResult == async_https::Status::BufferTooSmall) return Result::UnsupportedMediaType;
    if (headerResult != async_https::Status::Ok) {
        if (headerResult == async_https::Status::InvalidState) return Result::InvalidState;
        if (headerResult == async_https::Status::NoMemory) return Result::NoMemory;
        return Result::InvalidArgument;
    }
    if (!detail::isJsonMediaType(contentType)) return Result::UnsupportedMediaType;
    if (detail::cancelledOrExpired(request)) return detail::requestTermination(request);

    const DeserializationError error = deserializeJson(
        document, request.body(), request.bodyBytes(),
        DeserializationOption::NestingLimit(limits.maxNesting));
    if (parseError != nullptr) *parseError = error;
    if (detail::cancelledOrExpired(request)) return detail::requestTermination(request);
    return detail::mapParseError(error);
}

inline Result sendJsonResponse(async_https::ResponseWriter& response,
                                const JsonDocument& document,
                                ArduinoJson::Allocator* allocator,
                                const StreamLimits& limits) {
    if (allocator == nullptr || limits.chunkBytes == 0 || limits.maxResponseBytes == 0 ||
        limits.chunkBytes > response.maxChunkBytes()) return Result::InvalidArgument;
    if (document.allocator() != allocator) return Result::AllocatorMismatch;
    if (response.isCancelled()) return Result::Cancelled;
    if (document.overflowed()) return Result::NoMemory;
    const size_t serializedBytes = measureJson(document);
    const size_t maximum = limits.maxResponseBytes < response.maxResponseBytes()
                               ? limits.maxResponseBytes : response.maxResponseBytes();
    if (serializedBytes > maximum) return Result::OutputTooLarge;
    detail::AllocatorBuffer buffer(allocator, limits.chunkBytes);
    if (buffer.data() == nullptr) return Result::NoMemory;
    if (response.setContentType("application/json; charset=utf-8") != async_https::Status::Ok)
        return Result::ResponseFailed;

    detail::ResponseChunkWriter writer(response, buffer.data(), limits.chunkBytes, maximum);
    const size_t encodedBytes = serializeJson(document, writer);
    if (writer.result() != Result::Ok || encodedBytes != serializedBytes ||
        writer.accepted() != serializedBytes) {
        response.abort();
        return writer.result() == Result::Ok ? Result::SerializationFailed : writer.result();
    }
    const Result flushed = writer.flush();
    if (flushed != Result::Ok) {
        response.abort();
        return flushed;
    }
    const Result finish = detail::mapWriteResult(response.finishChunks());
    if (finish != Result::Ok) {
        response.abort();
        return finish;
    }
    return Result::Ok;
}

inline const char* httpStatusFor(Result result) {
    switch (result) {
        case Result::Ok: return "200 OK";
        case Result::ContentTypeMissing:
        case Result::UnsupportedMediaType: return "415 Unsupported Media Type";
        case Result::EmptyBody:
        case Result::BodyLengthMismatch:
        case Result::MalformedJson:
        case Result::IncompleteJson:
        case Result::NestingLimit: return "400 Bad Request";
        case Result::BodyTooLarge:
        case Result::OutputTooLarge: return "413 Payload Too Large";
        case Result::NoMemory: return "503 Service Unavailable";
        case Result::TimedOut: return nullptr;
        case Result::Cancelled: return nullptr;
        case Result::InvalidArgument:
        case Result::InvalidState:
        case Result::AllocatorMismatch: return "500 Internal Server Error";
        case Result::SerializationFailed:
        case Result::ResponseFailed: return "500 Internal Server Error";
        default: return "500 Internal Server Error";
    }
}

inline const char* errorTextFor(Result result) {
    switch (result) {
        case Result::ContentTypeMissing: return "Content-Type is required";
        case Result::UnsupportedMediaType: return "Expected a JSON media type";
        case Result::EmptyBody: return "JSON request body is empty";
        case Result::BodyTooLarge: return "JSON request body exceeds configured limit";
        case Result::BodyLengthMismatch: return "JSON request body length is inconsistent";
        case Result::MalformedJson: return "Malformed JSON";
        case Result::IncompleteJson: return "Incomplete JSON";
        case Result::NestingLimit: return "JSON nesting limit exceeded";
        case Result::NoMemory: return "JSON memory unavailable";
        case Result::TimedOut: return nullptr;
        case Result::Cancelled: return nullptr;
        case Result::InvalidArgument:
        case Result::InvalidState:
        case Result::AllocatorMismatch: return "JSON adapter configuration error";
        case Result::OutputTooLarge: return "JSON response exceeds configured limit";
        case Result::SerializationFailed:
        case Result::ResponseFailed: return "JSON response could not be completed";
        case Result::Ok: return "OK";
        default: return "JSON adapter error";
    }
}

}  // namespace async_https_json

