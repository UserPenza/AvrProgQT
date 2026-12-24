#!/usr/bin/env bash
# Full check: Release build, unit/UI tests, ASan+UBSan build and tests, smoke test.
#
# Qt is taken from the system (qt6-base-dev) by default; for a Qt installed in a
# non-standard prefix point QT_PREFIX at it:
#   QT_PREFIX="$HOME/Qt/6.8.0/gcc_64" ./scripts/check.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QT_PREFIX="${QT_PREFIX:-}"

CMAKE_QT_ARGS=()
if [ -n "$QT_PREFIX" ]; then
    CMAKE_QT_ARGS+=("-DCMAKE_PREFIX_PATH=$QT_PREFIX")
fi

echo "== Configure and build (Release) =="
cmake -S "$ROOT" -B "$ROOT/build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    "${CMAKE_QT_ARGS[@]}" \
    -DAVRPROGQT_BUILD_TESTS=ON
cmake --build "$ROOT/build"

echo "== ctest (Release) =="
ctest --test-dir "$ROOT/build" --output-on-failure

echo "== Configure and build (ASan + UBSan) =="
cmake -S "$ROOT" -B "$ROOT/build-asan" -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug \
    "${CMAKE_QT_ARGS[@]}" \
    -DAVRPROGQT_BUILD_TESTS=ON \
    -DAVRPROGQT_SANITIZE=ON
cmake --build "$ROOT/build-asan"

echo "== ctest (ASan + UBSan) =="
ASAN_OPTIONS="detect_leaks=0:abort_on_error=1" \
UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1" \
ctest --test-dir "$ROOT/build-asan" --output-on-failure

echo "== Smoke test with fake avrdude =="
"$ROOT/tests/scripts/smoke_fake_avrdude.sh" "$ROOT/build/AvrProgQT"

echo "All checks passed."
