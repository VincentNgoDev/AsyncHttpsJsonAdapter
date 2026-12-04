# Compatibility

## AsyncHttpsJsonAdapter 0.1.0

This is the Adapter's own version. It is independent from the version of its Core dependency; the two repositories do not use lockstep versioning.

| Dependency | Tested version | Evidence in this release |
| --- | --- | --- |
| AsyncHttpsServer | `0.1.0` | Adapter CI checks out the immutable Core commit recorded in `.github/workflows/ci.yml`. |
| ArduinoJson | `7.4.3` | Version used by Adapter host regression tests and examples. |
| Arduino-ESP32 Core | `3.3.3` | Version used by the S2/S3 compile jobs. |

No later Core or ArduinoJson version is claimed compatible by Adapter `0.1.0`. An SDK, Core, or ArduinoJson release does not automatically expand this compatibility range. The Adapter project must deliberately update its declaration and CI matrix after testing the exact candidate versions.

The Core has no ArduinoJson dependency and never depends on this Adapter. The Adapter inherits Core board and security limitations documented in the Core repository's `docs/BOARD_COMPATIBILITY.md` and `docs/KNOWN_LIMITATIONS.md`.

`library.properties` constraints allow package installation of minimum dependency versions; they do not certify every later dependency version. This compatibility table and CI matrix are authoritative for the versions tested by this Adapter release.
