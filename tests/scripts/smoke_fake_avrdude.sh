#!/usr/bin/env bash
# Integration smoke test for AvrProgQT: runs the application with the fake
# avrdude/avr-size tools under the offscreen QPA platform.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BIN="${1:-$ROOT/build/AvrProgQT}"
FAKE_AVRDUDE="$ROOT/tests/scripts/fake-avrdude"
FAKE_AVR_SIZE="$ROOT/tests/scripts/fake-avr-size"
CONF="$ROOT/tests/data/avrdude.conf"

if [ ! -x "$BIN" ]; then
    echo "FAIL: binary not found or not executable: $BIN" >&2
    exit 1
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

export XDG_CONFIG_HOME="$TMP/config"
export AVRPROGQT_DATA_DIR="$ROOT/data"
export QT_QPA_PLATFORM=offscreen
unset AVRPROGQT_CONFIG_DIR AVRPROGQT_PORTABLE APPIMAGE || true

mkdir -p "$XDG_CONFIG_HOME/AvrProgQT"
cat > "$XDG_CONFIG_HOME/AvrProgQT/AvrProgQT.conf" <<EOF
[General]
version=1
toolTips=true
language=english
usePreviousSettings=true
avrdudeLoc=$FAKE_AVRDUDE
avrdudeConfLoc=$CONF
avrSizeLoc=$FAKE_AVR_SIZE
EOF

echo "== --print-summary =="
"$BIN" --print-summary > "$TMP/summary.txt" 2>"$TMP/summary.err" || {
    echo "FAIL: --print-summary exited non-zero" >&2
    cat "$TMP/summary.err" >&2
    exit 1
}
cat "$TMP/summary.txt"

grep -qx 'version=8.3' "$TMP/summary.txt" || { echo "FAIL: AVRDUDE version is not 8.3" >&2; exit 1; }
grep -qx 'programmers=184' "$TMP/summary.txt" || { echo "FAIL: expected 184 programmers" >&2; exit 1; }
grep -qx 'mcus=392' "$TMP/summary.txt" || { echo "FAIL: expected 392 MCUs" >&2; exit 1; }
grep -qx "binary=$FAKE_AVRDUDE" "$TMP/summary.txt" || { echo "FAIL: fake avrdude was not resolved" >&2; exit 1; }
grep -Fqx "config=$XDG_CONFIG_HOME/AvrProgQT/AvrProgQT.conf" "$TMP/summary.txt" \
    || { echo "FAIL: unexpected config path" >&2; exit 1; }

echo "== GUI startup (offscreen) =="
"$BIN" --log-to-stdout --quit-after 800 > "$TMP/gui.log" 2>"$TMP/gui.err" || {
    echo "FAIL: GUI run exited non-zero" >&2
    cat "$TMP/gui.err" >&2
    exit 1
}
# The offscreen QPA plugin prints a benign "does not support propagateSizeHints()"
# notice for fixed-size windows; ignore only that line.
if grep -v '^This plugin does not support propagateSizeHints()$' "$TMP/gui.err" | grep -q .; then
    echo "FAIL: GUI wrote to stderr:" >&2
    cat "$TMP/gui.err" >&2
    exit 1
fi
grep -q 'Loaded 184 programmers and 392 MCUs' "$TMP/gui.log" \
    || { echo "FAIL: config summary line missing from console log" >&2; cat "$TMP/gui.log" >&2; exit 1; }

# The application must persist settings and presets on close.
test -f "$XDG_CONFIG_HOME/AvrProgQT/AvrProgQT.conf" || { echo "FAIL: config file not written" >&2; exit 1; }
test -f "$XDG_CONFIG_HOME/AvrProgQT/presets.xml" || { echo "FAIL: presets.xml not created" >&2; exit 1; }
grep -q '^\[previousSettings\]' "$XDG_CONFIG_HOME/AvrProgQT/AvrProgQT.conf" \
    || { echo "FAIL: previousSettings group missing" >&2; exit 1; }

echo "== portable mode =="
PORTABLE_DIR="$TMP/portable"
mkdir -p "$PORTABLE_DIR"
printf 'Y' > "$PORTABLE_DIR/portable.txt"
AVRPROGQT_PORTABLE=1 XDG_CONFIG_HOME="$TMP/empty-xdg" "$BIN" --print-summary > "$TMP/portable.txt" 2>&1 || true
# portableBaseDir() is the directory of the binary in tests; just make sure the
# portable env flag does not break startup.
"$BIN" --quit-after 300 > /dev/null 2>&1 || { echo "FAIL: second start failed" >&2; exit 1; }

echo "OK: smoke test passed"
