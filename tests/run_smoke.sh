#!/usr/bin/env bash
# Build and run the host-side smoke tests for PKGj:
#   * src/version.hpp   (release version comparison used by the update check)
#   * src/bgdlqueue.hpp (LiveArea wait queue parser/serialiser)
# Usage: tests/run_smoke.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-g++}"
OUT_DIR="${TMPDIR:-/tmp}/pkgj-queue-smoke"
mkdir -p "$OUT_DIR"

"$CXX" -std=c++17 -Wall -Wextra -Werror \
    -I "$ROOT/src" \
    "$ROOT/tests/version_test.cpp" \
    -o "$OUT_DIR/version_test"

"$CXX" -std=c++17 -Wall -Wextra -Werror \
    -I "$ROOT/src" \
    "$ROOT/tests/bgdl_queue_test.cpp" \
    -o "$OUT_DIR/bgdl_queue_test"

"$OUT_DIR/version_test"
"$OUT_DIR/bgdl_queue_test"
