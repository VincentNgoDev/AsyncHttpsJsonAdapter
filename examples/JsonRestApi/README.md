# JsonRestApi example

This sketch accepts `POST /api/echo` with `Content-Type: application/json`, parses a bounded body, updates a small JSON response, and serializes it in chunks. The route object and allocator are global and outlive the registered route. The handler checks serialization status and aborts if the response has already begun or cannot be safely replaced with an error.

A local test AP named `AsyncHttpsJsonDemo` starts with password `async-https-demo`. The self-signed certificate is disposable public test material; the browser will show a trust warning. Never use it in production.

`ExampleTlsCredentials.h` is in the adjacent `common` folder. Both JSON examples require initialized PSRAM and the paired AsyncHttpsServer library.