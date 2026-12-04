# Release Management

## Independent versioning

AsyncHttpsJsonAdapter follows Semantic Versioning in this repository. Its initial version is `0.1.0`; releases use Adapter-owned tags (`vMAJOR.MINOR.PATCH`), changelog entries, roadmap, and release schedule. Adapter version decisions are independent from AsyncHttpsServer. There is no lockstep versioning requirement, and an Adapter release is not required for every Core release.

The Adapter depends on Core API versions it explicitly declares and tests. Its own version (`AsyncHttpsJsonAdapter`) must always be distinguished from its Core dependency (`AsyncHttpsServer`) and ArduinoJson dependency. The Core never depends on this Adapter.

## v0.1.0 compatibility declaration

| Package | Version used by this Adapter release | Evidence and scope |
| --- | --- | --- |
| AsyncHttpsJsonAdapter | `0.1.0` | This repository's independent version. |
| AsyncHttpsServer | `0.1.0` | The CI workflow checks out the immutable Core commit recorded in `.github/workflows/ci.yml`; it corresponds to Core `0.1.0`. |
| ArduinoJson | `7.4.3` | Exact version used by the Adapter host tests and examples in this release. |
| Arduino-ESP32 Core | `3.3.3` | Exact SDK baseline used by the compile matrix. |

This table lists the versions tested or qualified for this Adapter release. It does not claim compatibility with later Core or ArduinoJson versions. `library.properties` dependency constraints are package-manager installation metadata, not evidence that every later version has passed the compatibility suite.

## Compatibility and release process

- Keep a versioned compatibility table in `docs/COMPATIBILITY.md` and list every supported Core version in the Adapter CI matrix.
- Add a Core version to the supported matrix only after testing that exact source version against the Adapter host suite, sanitizers, and supported compile jobs.
- Do not infer compatibility with a future Core release. A Core release does not automatically change this table or trigger an Adapter version bump.
- Decide whether an Adapter patch/minor/major release is needed based on Adapter changes and its own SemVer policy.
- Maintain this repository's `CHANGELOG.md`, roadmap, tags, and release schedule independently from Core.
- Create Adapter tags and releases only after this repository's own release qualification and owner approval.
- Do not create, move, or require a Core tag as a side effect of an Adapter release.

While Core is private, the Adapter CI workflow pins a full Core commit SHA and checks it out with a read-only Core deploy key stored as the `CORE_REPO_READ_KEY` Adapter repository secret. The deploy key is scoped to the Core repository and cannot write to it. After Core is public and its `v0.1.0` tag exists, setting the Adapter repository variable `CORE_REPOSITORY_PUBLIC=true` selects that public tag without a private credential. Keep this switch unset while the Core repository is private.
