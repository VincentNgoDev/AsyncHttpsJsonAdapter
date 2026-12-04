# Changelog

## 0.1.0 — Initial release

This project follows independent Semantic Versioning. AsyncHttpsServer has its own release lifecycle; Adapter releases are not lockstep. See `docs/RELEASE_MANAGEMENT.md`.

- Header-only JSON adapter for AsyncHttpsServer.
- Bounded JSON body parsing, nesting, serialized output, and response chunk limits.
- Caller-owned ArduinoJson allocator contract.
- Explicit handling of incomplete documents, cancellation, timeouts, and response failures.
