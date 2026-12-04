#!/usr/bin/env python3
"""Reject ArduinoJson versions outside the qualified 7.4.3 dependency."""
from pathlib import Path
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: check_dependency_version.py <ArduinoJson src directory>")
root = Path(sys.argv[1])
if not (root / "ArduinoJson.h").is_file():
    raise SystemExit(f"ArduinoJson.h not found under {root}")
version_file = root / "ArduinoJson" / "version.hpp"
version = version_file.read_text(encoding="utf-8-sig")
for token in ("#define ARDUINOJSON_VERSION_MAJOR 7", "#define ARDUINOJSON_VERSION_MINOR 4", "#define ARDUINOJSON_VERSION_REVISION 3"):
    if token not in version:
        raise SystemExit(f"ArduinoJson dependency must be 7.4.3; missing {token}")
print("ArduinoJson dependency version 7.4.3: PASS")
