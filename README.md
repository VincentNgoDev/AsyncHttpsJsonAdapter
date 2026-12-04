# AsyncHttpsJsonAdapter v0.1.0

AsyncHttpsJsonAdapter is an optional, header-only companion for JSON request parsing and bounded HTTP response serialization. The Core library has no ArduinoJson dependency.

## Dependencies and compatibility

- This Adapter release is `0.1.0`. Its independently versioned Core dependency is AsyncHttpsServer `0.1.0`, tested from the immutable Core commit in the CI workflow.
- ArduinoJson `7.4.3` is the exact version used by this release's host tests and examples. Other versions are not qualified.
- Arduino-ESP32 Core `3.3.3` is the compile baseline.
- Later Core or ArduinoJson versions are not qualified unless added to this repository's compatibility declaration and CI matrix. See [Compatibility](docs/COMPATIBILITY.md) and [Release Management](docs/RELEASE_MANAGEMENT.md).

## Install

In Arduino IDE, choose **Sketch > Include Library > Add .ZIP Library...** and select the AsyncHttpsJsonAdapter release ZIP. Install the qualified AsyncHttpsServer Core and ArduinoJson 7.4.3 dependency separately. For a source checkout, copy the `AsyncHttpsJsonAdapter` folder into your sketchbook's `libraries` directory and restart the IDE. The Core itself does not depend on this Adapter.
- ESP32 targets and Arduino-ESP32 Core must meet the Core library's PSRAM and compatibility requirements.

## Memory ownership

The application supplies and owns the `ArduinoJson::Allocator`. The adapter does not create a global allocator or impose a strict aggregate document allocation budget. Body byte limit, nesting depth, serialized output limit, and chunk size are separate bounds. Size the allocator for the document shape and concurrent route workload.

## Examples

- `examples/JsonRestApi`: bounded JSON parse and small response.
- `examples/JsonStreaming`: JSON array serialized as bounded HTTP chunks.

The example uses a local AP and a disposable self-signed test certificate. Do not use those credentials in a product. See the [Developer Guide](docs/DEVELOPER_GUIDE.md), [API Reference](docs/API_REFERENCE.md), [Adapter Guide](docs/ADAPTER_GUIDE.md), and [Release Management](docs/RELEASE_MANAGEMENT.md).

## Tests

Install ArduinoJson 7.4.3 and provide its `src` directory plus the Core source version pinned by this Adapter's CI to `tests/run_host_tests.ps1`. See `tests/README.md` for exact commands and limitations. The runner does not access a board.

For sketches that use HTTP method constants, include `<http_parser.h>` before `<AsyncHttpsServer.h>` as described in the Core README. For community board reports, use the Core's Board Compatibility template after redacting identifiers and credentials.

## Quick start

A `JsonRoute` owns no global allocator; keep its caller-owned allocator alive for the server lifetime. This setup shape follows `examples/JsonRestApi/JsonRestApi.ino`:

```cpp
PsramJsonAllocator allocator;
async_https_json::JsonRoute route(&allocator, 1024, 8, handleJson);
if (route.registerRoute(server, HTTP_POST, "/api/echo") != async_https::Status::Ok) {
    // Handle registration failure before starting the server.
}
```

The Core must be configured with live certificate/key buffers, PSRAM initialized, and the MbedTLS PSRAM-only allocator installed before networking. Check `deserializeRequest()` and `sendJsonResponse()` results; see the Adapter Guide for error handling before and after response transmission starts.
