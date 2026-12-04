# JsonStreaming example

This sketch accepts `POST /api/values`, constructs a bounded JSON array, and emits the response in 128-byte chunks. It checks `JsonDocument::overflowed()` and the adapter result before reporting success. If serialization fails before transmission, it maps the failure to an error response; after bytes are sent, it aborts instead of changing representation.

Connect to the local `AsyncHttpsJsonStream` AP using password `async-https-demo`, then send a JSON request with a client that accepts the disposable test certificate. The certificate is not trusted and must not be used for a product.

The body, nesting, output and chunk settings are separate bounds, not an aggregate JsonDocument allocation budget. The example's allocator requests PSRAM only.