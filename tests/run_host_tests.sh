#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd -- "$(dirname -- "$0")" && pwd)"
ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd)"
CXX="${CXX:-g++}"
PYTHON="${PYTHON:-python3}"
CORE_PATH="${ASYNC_HTTPS_CORE_PATH:-}"
JSON_PATH="${ARDUINOJSON_743_SRC:-}"
if [[ -z "$CORE_PATH" || -z "$JSON_PATH" ]]; then
  echo "Set ASYNC_HTTPS_CORE_PATH and ARDUINOJSON_743_SRC to the paired Core candidate and ArduinoJson 7.4.3 src directory." >&2
  exit 2
fi
"$PYTHON" "$SCRIPT_DIR/check_dependency_version.py" "$JSON_PATH"
BUILD_DIR="${TMPDIR:-/tmp}/async-https-json-adapter-host-tests"
mkdir -p "$BUILD_DIR"
read -r -a EXTRA_CXXFLAGS <<< "${CXXFLAGS:-}"
"$CXX" "${EXTRA_CXXFLAGS[@]}" -std=c++17 -Wall -Wextra -Werror -pthread -DASYNC_HTTPS_TEST_HOOKS \
  -I "$SCRIPT_DIR/host_stubs" -I "$CORE_PATH/src" -I "$ROOT/src" -I "$JSON_PATH" \
  "$SCRIPT_DIR/test_json_adapter.cpp" "$SCRIPT_DIR/host_stubs/stub_runtime.cpp" \
  "$CORE_PATH/src/ResponseWriter.cpp" "$CORE_PATH/src/RequestView.cpp" \
  -o "$BUILD_DIR/test_json_adapter"
"$BUILD_DIR/test_json_adapter"
for profile in \
  "$ROOT/extras/tests/profiles/JsonCoreFirst.cpp" \
  "$ROOT/extras/tests/profiles/JsonCoreLast.cpp" \
  "$ROOT/extras/tests/profiles/JsonAdapterSurface.cpp" \
  "$ROOT/extras/tests/profiles/ArduinoJsonCustomCompatibility/JsonCustomCoreFirst.cpp" \
  "$ROOT/extras/tests/profiles/ArduinoJsonCustomCompatibility/JsonCustomCoreLast.cpp" \
  "$ROOT/extras/tests/profiles/ArduinoJsonCustomCompatibility/JsonAdapterSurface.cpp"; do
  "$CXX" "${EXTRA_CXXFLAGS[@]}" -std=c++17 -Wall -Wextra -Werror -DASYNC_HTTPS_TEST_HOOKS \
    -I "$SCRIPT_DIR/host_stubs" -I "$CORE_PATH/src" -I "$ROOT/src" -I "$JSON_PATH" -I "$(dirname "$profile")" \
    -c "$profile" -o "$BUILD_DIR/$(basename "${profile%.cpp}").o"
done
echo "ArduinoJson Core-first/Core-last and adapter surface profiles: PASS"
