#!/usr/bin/env bash
# Compila e roda no PC os testes de parsers, fusos e bateria.
# Uso: tools/run_tests.sh [pasta com respostas reais salvas]
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
JSON="${ARDUINOJSON_DIR:-$ROOT/.pio/libdeps/es3c28p/ArduinoJson}"
BIN="$ROOT/.pio/test_parsers"
mkdir -p "$(dirname "$BIN")"

g++ -std=c++17 -Wall -Wextra -I"$JSON/src" -I"$ROOT/src" "$ROOT"/tools/test_parsers.cpp \
    "$ROOT"/src/data/*_parsers.cpp "$ROOT"/src/model/*.cpp "$ROOT"/src/power/battery_estimator.cpp -o "$BIN"
"$BIN" "$@"
