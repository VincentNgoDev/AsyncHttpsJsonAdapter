# Public API Naming Convention

AsyncHttpsJsonAdapter uses operation-specific names that distinguish route registration, parsing, serialization, and result mapping.

- `register...` registers an adapter route with Core; registration does not imply that a request has already run.
- `deserialize...` parses a request into an application-owned ArduinoJson document.
- `send...Response` serializes and sends a complete response through Core's bounded response writer.
- `...For` names a pure mapping helper such as `httpStatusFor` or `errorTextFor`.

The v0.1.0 surface is a clean break: superseded names are not retained as aliases or deprecated wrappers. `async_https_json::detail` is internal implementation and is not a supported application interface.
