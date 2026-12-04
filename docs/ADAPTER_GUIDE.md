# JSON adapter guide

The adapter is optional and does not alter Core ownership. `JsonRoute` registers itself as Core route context, so the route object, allocator, callback, and user context must remain alive until Core has stopped and drained. Each parsed `JsonDocument` is callback-scoped.

`ParseLimits` bounds body bytes and nesting separately. `StreamLimits` bounds serialized output and each chunk separately. These values do not impose a strict aggregate allocation limit on `JsonDocument`; the caller owns the allocator and must size it for the document and concurrency workload.

Register routes with `JsonRoute::registerRoute()`. Check `deserializeRequest()` and `sendJsonResponse()` results. Incomplete documents must not be serialized as successful responses. If no response bytes have been sent and no terminal response exists, the caller may return a mapped error; after transmission begins, abort the response rather than replacing the representation. Core owns timeout and cancellation terminal behavior.

ArduinoJson 7.4.3 is the only ArduinoJson version qualified for v0.1.0. Other versions are unverified.
