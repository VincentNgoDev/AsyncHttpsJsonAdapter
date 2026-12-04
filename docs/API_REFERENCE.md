# AsyncHttpsJsonAdapter API Reference

The API reference is generated from `src/AsyncHttpsJsonAdapter.h` and its implementation header with Doxygen. Run from the library root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/generate_docs.ps1
```

Generated HTML stays under the ignored `build/doxygen/html/` directory. The source declaration and its documentation are authoritative.

## Adapter relationships

![Adapter public type relationships generated from source](diagrams/adapter-api-relationships.svg)

![Adapter header dependencies generated from source includes](diagrams/adapter-header-dependencies.svg)

![JSON parsing and serialization call graph generated from source](diagrams/adapter-json-call-graph.svg)

![Bounded JSON response serialization call graph generated from source](diagrams/adapter-json-send-response-call-graph.svg)

![Public JSON parser call site for parse-error mapping generated from source](diagrams/adapter-json-parse-callers.svg)

The adapter depends on the Core `RequestView`, `ResponseWriter`, and `AsyncHttpsServer` APIs and on ArduinoJson 7.4.3 for the qualified configuration. See the Core `docs/API_REFERENCE.md` in the adjacent `AsyncHttpsServer` repository for the Core contract.

## Public API levels

- **Essential:** `JsonRoute::registerRoute` for applications that want Core to parse JSON and dispatch a callback; `sendJsonResponse` for bounded JSON output.
- **Advanced:** `deserializeRequest` when an application needs explicit control over parse limits and error handling.
- **Low-level integration:** the Core request binding and ownership operations are documented in the Core API reference and are intended for adapters.
- **Internal implementation:** `async_https_json::detail` helpers are excluded from the supported public surface.
