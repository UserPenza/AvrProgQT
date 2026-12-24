#!/usr/bin/env bash
# Builds a self-extracting AvrProgQT .run launcher (variant C):
# POSIX shell header + tar.gz payload. Requires only sh, tar and gzip
# (no FUSE, no Qt, no AVRDUDE on the target system).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${APP_VERSION:-1.1}"
APPDIR="${APPDIR:-$ROOT/build-appimage/AppDir}"
DIST_DIR="${DIST_DIR:-$ROOT/release}"
OUT="$DIST_DIR/AvrProgQT-$VERSION-x86_64.run"

die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }
[ -d "$APPDIR" ] || die "AppDir not found: $APPDIR (build AppImage first or set APPDIR)"
mkdir -p "$DIST_DIR"

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "== Pack AppDir (tar.gz) =="
tar -C "$APPDIR" -czf "$TMP/payload.tar.gz" .

cat > "$TMP/header.sh" <<'HEADER'
#!/bin/sh
# AvrProgQT @VERSION@ self-extracting launcher (no FUSE required).
set -e
VERSION="@VERSION@"
CACHE="${XDG_CACHE_HOME:-$HOME/.cache}/avrprogqt/$VERSION"
if [ ! -x "$CACHE/AppRun" ] || [ ! -f "$CACHE/.stamp-$VERSION" ]; then
    TMPD="$(mktemp -d "${TMPDIR:-/tmp}/avrprogqt.XXXXXX")"
    PAYLOAD_LINE=@PAYLOAD_LINE@
    tail -n +"$PAYLOAD_LINE" "$0" | tar -xz -C "$TMPD"
    touch "$TMPD/.stamp-$VERSION"
    mkdir -p "$(dirname "$CACHE")"
    rm -rf "$CACHE"
    mv "$TMPD" "$CACHE"
fi
exec "$CACHE/AppRun" "$@"
exit 1
HEADER

sed -i "s/@VERSION@/$VERSION/g" "$TMP/header.sh"
HEADER_LINES="$(wc -l < "$TMP/header.sh")"
PAYLOAD_LINE=$((HEADER_LINES + 1))
sed -i "s/@PAYLOAD_LINE@/$PAYLOAD_LINE/" "$TMP/header.sh"

cat "$TMP/header.sh" "$TMP/payload.tar.gz" > "$OUT"
chmod +x "$OUT"
echo "== Result =="
ls -lh "$OUT"
echo "$OUT"
