#!/usr/bin/env bash
# AvrProgQT launcher (variant B): starts the AppImage directly when FUSE is
# available, otherwise falls back to --appimage-extract-and-run (works on a
# clean Debian 12 without libfuse2).
set -euo pipefail

DIR="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" && pwd)"
VERSION="1.1"

IMG="${AVRPROGQT_APPIMAGE:-}"
if [ -z "$IMG" ]; then
    for candidate in \
        "$DIR/AvrProgQT-$VERSION-x86_64-debian12.AppImage" \
        "$DIR/AvrProgQT-$VERSION-x86_64.AppImage" \
        "$DIR/AvrProgQT-$VERSION-x86_64-debian13.AppImage" \
        "$DIR/release/AvrProgQT-$VERSION-x86_64-debian12.AppImage" \
        "$DIR/dist/AvrProgQT-$VERSION-x86_64-debian12.AppImage" \
        "$DIR/dist/AvrProgQT-$VERSION-x86_64.AppImage"; do
        if [ -x "$candidate" ]; then
            IMG="$candidate"
            break
        fi
    done
fi

if [ -z "$IMG" ] || [ ! -x "$IMG" ]; then
    echo "AvrProgQT AppImage not found near $DIR" >&2
    exit 1
fi

if [ -e /dev/fuse ] && [ "$(ldconfig -p 2>/dev/null | grep -c 'libfuse\.so\.2' || true)" -gt 0 ]; then
    exec "$IMG" "$@"
fi
exec "$IMG" --appimage-extract-and-run "$@"
