# Adapter regression tests

Required: C++17 compiler, Core candidate path and ArduinoJson 7.4.3 source. The host suite intentionally rejects other ArduinoJson versions.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run_host_tests.ps1 `
  -CoreLibraryPath <path-to-AsyncHttpsServer> `
  -ArduinoJsonSrcPath <path-to-ArduinoJson-7.4.3-src>
```

Equivalent environment variables are `ASYNC_HTTPS_CORE_PATH`, `ARDUINOJSON_743_SRC`, `CXX`, and `CXXFLAGS`. Set `CXXFLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer` to enable applicable sanitizers. Output is written under the system temporary directory. The runner compiles the Adapter against the supplied paired Core source and does not access a board.

The checked-in compatibility profiles are source compile profiles; they do not count as runtime validation of unlisted ArduinoJson versions.
Bash runner: `ASYNC_HTTPS_CORE_PATH=/path/to/AsyncHttpsServer ARDUINOJSON_743_SRC=/path/to/ArduinoJson-7.4.3/src bash tests/run_host_tests.sh`. It enforces the same exact dependency version and builds into the system temporary directory.
The runner also compile-checks the Core-first/Core-last ArduinoJson include-order probes and normal/custom adapter-surface profiles as object files. These are compile-only surfaces, not runtime claims.


## CI access to the paired Core

While the Core repository is private, Adapter CI checks out the immutable Core commit recorded in `.github/workflows/ci.yml` using a read-only deploy key scoped to the Core repository and stored as the Adapter secret `CORE_REPO_READ_KEY`. It does not assume that the default `GITHUB_TOKEN` can read a different private repository. When the Core repository is public, setting the Adapter repository variable `CORE_REPOSITORY_PUBLIC=true` selects the Core `v0.1.0` source without a private credential. ArduinoJson is pinned to 7.4.3 in host tests and example compilation. Fork pull requests skip jobs that need the private Core and its secret; the workflow does not use `pull_request_target`.
