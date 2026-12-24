#!/usr/bin/env bash
# Builds Debian 12 (bookworm) artifacts in a Docker container without touching
# the host system libraries:
#   release/AvrProgQT-1.1-x86_64-debian12.AppImage (A: universal AppImage, built on Debian 12)
#   dist/avrprogqt                       (B: launcher with extract-and-run fallback)
#   release/AvrProgQT-1.1-x86_64.run        (C: self-extracting launcher, no FUSE)
#   release/avrprogqt_1.1_amd64.deb         (D: .deb with private Qt in /opt/avrprogqt)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${APP_VERSION:-1.1}"
IMAGE="${IMAGE:-avrprogqt-deb12-builder}"
AVRDUDE_SRC_DIR="${AVRDUDE_SRC_DIR:-}"

if [ -z "$AVRDUDE_SRC_DIR" ]; then
    avrdude_path="$(command -v avrdude || true)"
    if [ -n "$avrdude_path" ]; then
        AVRDUDE_SRC_DIR="$(cd "$(dirname "$avrdude_path")/.." && pwd)"
    fi
fi

die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }
command -v docker >/dev/null || die "docker is required"
[ -x "$AVRDUDE_SRC_DIR/bin/avrdude" ] || die "AVRDUDE binary not found: ${AVRDUDE_SRC_DIR:-<empty>}/bin/avrdude (set AVRDUDE_SRC_DIR to a directory with bin/avrdude, etc/avrdude.conf, LICENSE.txt; unpacked avrdude 8.x release tarball)"
if [ ! -f "$AVRDUDE_SRC_DIR/etc/avrdude.conf" ] && [ ! -f "$AVRDUDE_SRC_DIR/avrdude.conf" ]; then
    die "avrdude.conf not found in $AVRDUDE_SRC_DIR/etc (set AVRDUDE_SRC_DIR)"
fi

if ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
    echo "== Build builder image ($IMAGE) =="
    docker build -f "$ROOT/packaging/docker/debian12.Dockerfile" -t "$IMAGE" "$ROOT"
fi

# AppImage runtime file: download once on the host (the build container may have
# no direct internet access for appimagetool); passed via --runtime-file.
if [ ! -f "$ROOT/tools/runtime-x86_64" ]; then
    mkdir -p "$ROOT/tools"
    echo "== Download AppImage runtime on host =="
    curl -fL --retry 3 -o "$ROOT/tools/runtime-x86_64" \
        "https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64"
fi

mkdir -p "$ROOT/release"

# Run as the host user so dist/ files are not owned by root; all build output
# stays inside the container (/tmp), only final artifacts are written to dist/.
docker run --rm \
    --user "$(id -u):$(id -g)" \
    -e HOME=/tmp/home \
    -e APP_VERSION="$VERSION" \
    -v "$ROOT:/src" \
    -v "$AVRDUDE_SRC_DIR:/avrdude:ro" \
    -w /src \
    "$IMAGE" bash -eo pipefail -c '
mkdir -p /tmp/home
echo "== Configure and build (Debian 12, system Qt) =="
cmake -S /src -B /tmp/build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=/usr \
    -DAVRPROGQT_BUILD_TESTS=ON
cmake --build /tmp/build

echo "== ctest =="
QT_QPA_PLATFORM=offscreen AVRPROGQT_DATA_DIR=/src/data \
    ctest --test-dir /tmp/build --output-on-failure

echo "== AppImage (Debian 12) =="
BUILD_DIR=/tmp/build-image \
APPDIR=/tmp/build-image/AppDir \
QT_PREFIX=/usr \
AVRDUDE_SRC_DIR=/avrdude \
TOOLS_DIR=/src/tools \
APPIMAGE_SUFFIX=-debian12 \
    /src/packaging/build-appimage.sh

echo "== Self-extracting .run (C) =="
APPDIR=/tmp/build-image/AppDir /src/packaging/build-run.sh

echo "== Debian package (D) =="
APPDIR=/tmp/build-image/AppDir /src/packaging/build-deb.sh

echo "== Launcher (B) =="
install -m 0755 /src/packaging/launcher.sh /src/release/avrprogqt

echo "== Artifacts =="
ls -lh /src/release
'
