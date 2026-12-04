# Contributing

Bug reports, focused feature proposals, board compatibility reports, and pull requests are welcome. This library is early-stage; discuss compatibility or API changes before investing in a large patch.

## Before opening a report

- Identify the library version, Arduino-ESP32 Core version, board/FQBN, memory/PSRAM configuration, and exact example.
- Include a minimal reproduction and sanitized compiler/runtime output.
- Remove Wi-Fi credentials, private keys, public IPs, device MAC addresses, and other identifying information.
- Do not post sensitive vulnerability details in a public issue or discussion. See `SECURITY.md`.

## Pull requests

- Keep changes scoped and preserve bounded ownership and cleanup contracts.
- Add or update regression tests for behavior changes; documentation-only changes should say so.
- Run the standalone host suite and relevant compile profile, and report exact commands/results.
- Disclose third-party code and licensing terms. Contributors must have the right to license their contribution under this project's MIT terms.
- Maintainer review is required. No pull request is auto-merged.

AI-assisted contributions are held to the same correctness, licensing, testing, and disclosure expectations as other contributions.

## Versioning and compatibility

AsyncHttpsJsonAdapter uses its own Semantic Versioning sequence, changelog, roadmap, tags, and release schedule, independent from AsyncHttpsServer. Its initial release is `0.1.0`; Core and Adapter are not lockstep. Every Adapter compatibility claim must name the exact tested Core and ArduinoJson versions, distinguish them from the Adapter's own version, and have matching CI coverage. Do not assume compatibility with future Core versions. See [Release Management](docs/RELEASE_MANAGEMENT.md) and [Compatibility](docs/COMPATIBILITY.md).
