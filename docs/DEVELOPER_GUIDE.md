# AsyncHttpsJsonAdapter Developer Guide

The Adapter adds bounded JSON parsing and chunked serialization while leaving document allocation with the application. The examples below progress from route registration to response-state handling. See the [API Reference](API_REFERENCE.md), [Adapter Guide](ADAPTER_GUIDE.md), and [Compatibility Guide](COMPATIBILITY.md) for the full contracts and tested dependency versions.

## Basic: register a JSON route

`examples/JsonRestApi/JsonRestApi.ino` keeps the caller-owned allocator and route object alive for the server lifetime. The route receives a parsed document and serializes the response with explicit byte and chunk bounds.

```cpp
async_https_json::JsonRoute jsonRoute(&jsonAllocator, 1024, 8, handleJson);
if (jsonRoute.registerRoute(server, HTTP_POST, "/api/echo") != async_https::Status::Ok) {
    // Keep the listener stopped and report the configuration failure.
}
```

`jsonAllocator` is an application-owned `ArduinoJson::Allocator`; size it for the document shape and concurrent route workload.

## Advanced: bounded streaming and failure handling

`examples/JsonStreaming/JsonStreaming.ino` checks `document.overflowed()` before serialization and applies output and chunk limits. If transmission has not started, the example can map a failure to a plain error response. Once bytes are sent, it aborts rather than replacing the response representation.

```cpp
async_https_json::StreamLimits limits;
limits.maxResponseBytes = 1024;
limits.chunkBytes = 128;
const auto result = async_https_json::sendJsonResponse(response, document, &allocator, limits);
if (result != async_https_json::Result::Ok) reportFailure(response, result);
```

The body-byte, nesting, output, and chunk bounds do not add up to a strict total `JsonDocument` allocation budget.

## Component relationships

![Adapter public API relationships generated from source](diagrams/adapter-api-relationships.svg)

## Parse and serialize paths

![Adapter JSON call graph generated from source](diagrams/adapter-json-call-graph.svg)

![Adapter JSON response call graph generated from source](diagrams/adapter-json-send-response-call-graph.svg)

![Public JSON parser call site for parse-error mapping generated from source](diagrams/adapter-json-parse-callers.svg)

## API levels and naming

- **Essential:** `JsonRoute::registerRoute` and `sendJsonResponse` cover common JSON route registration and bounded response serialization.
- **Advanced:** `deserializeRequest` exposes parsing for applications that need to choose parse limits and handle each result themselves.
- **Internal implementation:** helpers in `async_https_json::detail` are not supported application APIs.

See [API naming convention](API_NAMING_CONVENTION.md) for public naming patterns.

## Generate documentation

Run `powershell -NoProfile -ExecutionPolicy Bypass -File tools/generate_docs.ps1` from the Adapter root. Doxygen output is placed under ignored `build/doxygen/`; only the selected source-generated SVG files are retained in `docs/diagrams/`.
