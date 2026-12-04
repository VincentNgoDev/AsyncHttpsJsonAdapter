# AsyncHttpsJsonAdapter Architecture

`JsonRoute` adapts the Core callback model. The request body is parsed into a callback-scoped `JsonDocument`; the application-provided ArduinoJson allocator owns that document and the bounded temporary serialization buffer. Core remains responsible for request timeout, cancellation, and terminal response ownership.

![Adapter class and dependency relationships generated from source](diagrams/adapter-api-relationships.svg)

![Adapter header dependencies generated from source includes](diagrams/adapter-header-dependencies.svg)

![Adapter parse and serialization calls generated from source](diagrams/adapter-json-call-graph.svg)

![Public JSON parser call site for parse-error mapping generated from source](diagrams/adapter-json-parse-callers.svg)

The public Adapter types do not inherit from one another, so the generated Doxygen hierarchy has no inheritance edges.

See the [Adapter Guide](ADAPTER_GUIDE.md) for limits, error mapping, and object lifetime details.
