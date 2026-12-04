# AsyncHttpsJsonAdapter examples

- `JsonRestApi`: parse a small JSON request and return a bounded JSON response.
- `JsonStreaming`: build a bounded array and serialize it as HTTP chunks.

Both sketches require AsyncHttpsServer, ArduinoJson 7.4.3 for the qualified setup, board PSRAM enabled, and a local browser/client. They use an isolated test AP and a disposable self-signed certificate. See `docs/ADAPTER_GUIDE.md` and `docs/COMPATIBILITY.md`.