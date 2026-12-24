#!/usr/bin/env bash
# Builds a self-contained AvrProgQT AppImage for Linux x86-64.
#
# The AppImage bundles:
#   * the AvrProgQT binary and resources (Languages, bits.xml, presets.xml, icon)
#   * Qt 6 libraries and plugins (via linuxdeploy-plugin-qt)
#   * AVRDUDE (avrdude + avrdude.conf + license)
#
# Environment:
#   QT_PREFIX       Qt 6 prefix; default: auto-detected from qmake6/qmake
#                   (e.g. /usr for system Qt, ~/Qt/6.8.0/gcc_64 for Qt Online Installer)
#   AVRDUDE_SRC_DIR directory with bin/avrdude, etc/avrdude.conf and LICENSE.txt
#                   (unpacked AVRDUDE release tarball); default: derived from `avrdude` in PATH
#   AVRDUDE_VERSION expected AVRDUDE version; by default any detected version is accepted
#   APP_VERSION     application version (default: 1.1)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QT_PREFIX="${QT_PREFIX:-}"
if [ -z "$QT_PREFIX" ]; then
    QT_PREFIX="$(qmake6 -query QT_INSTALL_PREFIX 2>/dev/null || qmake -query QT_INSTALL_PREFIX 2>/dev/null || true)"
fi
AVRDUDE_SRC_DIR="${AVRDUDE_SRC_DIR:-}"
if [ -z "$AVRDUDE_SRC_DIR" ]; then
    avrdude_path="$(command -v avrdude || true)"
    if [ -n "$avrdude_path" ]; then
        AVRDUDE_SRC_DIR="$(cd "$(dirname "$avrdude_path")/.." && pwd)"
    fi
fi
AVRDUDE_BIN="$AVRDUDE_SRC_DIR/bin/avrdude"
AVRDUDE_CONF="$AVRDUDE_SRC_DIR/etc/avrdude.conf"
if [ ! -f "$AVRDUDE_CONF" ] && [ -f /etc/avrdude.conf ]; then
    AVRDUDE_CONF="/etc/avrdude.conf"
fi
AVRDUDE_LICENSE="$AVRDUDE_SRC_DIR/LICENSE.txt"
APP_VERSION="${APP_VERSION:-1.1}"
TOOLS_DIR="${TOOLS_DIR:-$ROOT/tools}"
BUILD_DIR="${BUILD_DIR:-$ROOT/build-appimage}"
APPDIR="${APPDIR:-$BUILD_DIR/AppDir}"
DIST_DIR="$ROOT/release"
APPIMAGE_SUFFIX="${APPIMAGE_SUFFIX:-}"
APPIMAGE="$DIST_DIR/AvrProgQT-$APP_VERSION-x86_64${APPIMAGE_SUFFIX}.AppImage"

RUN_APPIMAGE_TOOL=""

log() { printf '== %s ==\n' "$*"; }
die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }

[ -n "$QT_PREFIX" ] && [ -d "$QT_PREFIX" ] || die "Qt 6 not found: install qt6-base-dev or set QT_PREFIX (e.g. /usr or ~/Qt/6.8.0/gcc_64)"
[ -x "$AVRDUDE_BIN" ] || die "avrdude binary not found: ${AVRDUDE_BIN:-<empty>} (install avrdude or set AVRDUDE_SRC_DIR to an unpacked AVRDUDE 8.x tarball)"
[ -f "$AVRDUDE_CONF" ] || die "avrdude.conf not found: $AVRDUDE_CONF (set AVRDUDE_SRC_DIR)"

# Report the AVRDUDE version we are about to embed; fail only if AVRDUDE_VERSION is set.
avrdude_out="$("$AVRDUDE_BIN" -C "$AVRDUDE_CONF" -v 2>&1 || true)"
detected_avrdude_version="$(printf '%s\n' "$avrdude_out" | sed -n 's/^[Aa]vrdude version \([^ ,]*\).*/\1/p' | head -n1 || true)"
log "AVRDUDE: ${detected_avrdude_version:-unknown} ($AVRDUDE_BIN)"
if [ -n "${AVRDUDE_VERSION:-}" ] && [ "$detected_avrdude_version" != "$AVRDUDE_VERSION" ]; then
    die "expected AVRDUDE $AVRDUDE_VERSION but '$AVRDUDE_BIN' reports '${detected_avrdude_version:-unknown}'"
fi

log "Build AvrProgQT (Release)"
cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$QT_PREFIX" \
    -DAVRPROGQT_BUILD_TESTS=OFF
cmake --build "$BUILD_DIR"
[ -x "$BUILD_DIR/AvrProgQT" ] || die "build failed: $BUILD_DIR/AvrProgQT missing"

log "Fetch packaging tools into $TOOLS_DIR"
mkdir -p "$TOOLS_DIR"
fetch_tool() {
    local name="$1" url="$2"
    local target="$TOOLS_DIR/$name"
    if [ ! -x "$target" ]; then
        echo "Downloading $name..."
        curl -fL --retry 3 -o "$target" "$url" || die "failed to download $name"
        chmod +x "$target"
    fi
}
fetch_tool linuxdeploy-x86_64.AppImage \
    "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"
fetch_tool linuxdeploy-plugin-qt-x86_64.AppImage \
    "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage"
fetch_tool appimagetool-x86_64.AppImage \
    "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage"

# AppImages need libfuse2 to run directly; fall back to extract-and-run.
if [ -e /dev/fuse ] && [ "$(ldconfig -p 2>/dev/null | grep -c 'libfuse\.so\.2' || true)" -gt 0 ]; then
    RUN_APPIMAGE_TOOL=""
else
    RUN_APPIMAGE_TOOL="--appimage-extract-and-run"
    # Also make AppImages spawned by linuxdeploy (plugin-qt) extract-and-run.
    export APPIMAGE_EXTRACT_AND_RUN=1
fi

log "Prepare AppDir"
rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" \
         "$APPDIR/usr/share/avrdude" \
         "$APPDIR/usr/share/AvrProgQT/Languages" \
         "$APPDIR/usr/share/applications" \
         "$APPDIR/usr/share/icons/hicolor/256x256/apps"

install -m 0755 "$BUILD_DIR/AvrProgQT" "$APPDIR/usr/bin/AvrProgQT"
install -m 0755 "$AVRDUDE_BIN" "$APPDIR/usr/bin/avrdude"
install -m 0644 "$AVRDUDE_CONF" "$APPDIR/usr/share/avrdude/avrdude.conf"
if [ -f "$AVRDUDE_LICENSE" ]; then
    install -m 0644 "$AVRDUDE_LICENSE" "$APPDIR/usr/share/avrdude/LICENSE.txt"
fi
cp -r "$ROOT/data/Languages/." "$APPDIR/usr/share/AvrProgQT/Languages/"
install -m 0644 "$ROOT/data/bits.xml" "$APPDIR/usr/share/AvrProgQT/bits.xml"
install -m 0644 "$ROOT/data/presets.xml" "$APPDIR/usr/share/AvrProgQT/presets.xml"
install -m 0644 "$ROOT/data/icon.png" "$APPDIR/usr/share/AvrProgQT/icon.png"
install -m 0644 "$ROOT/data/icon.png" "$APPDIR/usr/share/icons/hicolor/256x256/apps/avrprogqt.png"
install -m 0644 "$ROOT/data/icon.png" "$APPDIR/avrprogqt.png"
install -m 0644 "$ROOT/packaging/AvrProgQT.desktop" "$APPDIR/usr/share/applications/AvrProgQT.desktop"
install -m 0644 "$ROOT/packaging/AvrProgQT.desktop" "$APPDIR/AvrProgQT.desktop"
install -m 0755 "$ROOT/packaging/AppRun" "$APPDIR/AppRun"

log "Deploy Qt via linuxdeploy"
export PATH="$QT_PREFIX/bin:$PATH"
QMAKE_BIN=""
if [ -x "$QT_PREFIX/bin/qmake" ]; then
    QMAKE_BIN="$QT_PREFIX/bin/qmake"
elif [ -x "$QT_PREFIX/bin/qmake6" ]; then
    QMAKE_BIN="$QT_PREFIX/bin/qmake6"
else
    QMAKE_BIN="$(command -v qmake6 || command -v qmake || true)"
fi
[ -n "$QMAKE_BIN" ] || die "qmake/qmake6 not found (set QT_PREFIX)"
export QMAKE="$QMAKE_BIN"

PLUGINS_DIR="$("$QMAKE_BIN" -query QT_INSTALL_PLUGINS 2>/dev/null || true)"
[ -n "$PLUGINS_DIR" ] || PLUGINS_DIR="$QT_PREFIX/plugins"

# Optional platform plugins: offscreen (tests/headless) and wayland (when available).
PLATFORM_PLUGINS=""
if [ -f "$PLUGINS_DIR/platforms/libqoffscreen.so" ]; then
    PLATFORM_PLUGINS="libqoffscreen.so"
fi
WAYLAND_PLUGINS=""
for wp in libqwayland.so libqwayland-egl.so libqwayland-generic.so; do
    if [ -f "$PLUGINS_DIR/platforms/$wp" ]; then
        WAYLAND_PLUGINS="${WAYLAND_PLUGINS:+$WAYLAND_PLUGINS;}$wp"
    fi
done
if [ -n "$WAYLAND_PLUGINS" ]; then
    PLATFORM_PLUGINS="${PLATFORM_PLUGINS:+$PLATFORM_PLUGINS;}$WAYLAND_PLUGINS"
    if [ -d "${PLUGINS_DIR%/plugins}/lib/cmake/Qt6WaylandClient" ] \
       || [ -d "$QT_PREFIX/lib/x86_64-linux-gnu/cmake/Qt6WaylandClient" ] \
       || [ -d "$QT_PREFIX/lib/cmake/Qt6WaylandClient" ]; then
        export EXTRA_QT_MODULES="waylandclient"
    fi
fi
export EXTRA_PLATFORM_PLUGINS="$PLATFORM_PLUGINS"
EXTRA_PLUGINS=""
for p in wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration; do
    if [ -d "$PLUGINS_DIR/$p" ]; then
        EXTRA_PLUGINS="${EXTRA_PLUGINS:+$EXTRA_PLUGINS;}$p"
    fi
done
export EXTRA_QT_PLUGINS="$EXTRA_PLUGINS"
export NO_STRIP=1
if [ -n "$RUN_APPIMAGE_TOOL" ]; then
    export APPIMAGE_EXTRACT_AND_RUN=1
fi
(cd "$TOOLS_DIR" && ./linuxdeploy-x86_64.AppImage $RUN_APPIMAGE_TOOL \
    --appdir "$APPDIR" \
    --executable "$APPDIR/usr/bin/AvrProgQT" \
    --desktop-file "$APPDIR/AvrProgQT.desktop" \
    --icon-file "$ROOT/data/icon.png" \
    --plugin qt)

# linuxdeploy-plugin-qt may skip wayland-graphics-integration-client on some Qt
# versions; copy the client buffer integration plugins manually (their library
# dependencies are already deployed with the wayland platform plugin).
if [ -d "$PLUGINS_DIR/wayland-graphics-integration-client" ]; then
    mkdir -p "$APPDIR/usr/plugins/wayland-graphics-integration-client"
    for wf in "$PLUGINS_DIR/wayland-graphics-integration-client"/*.so; do
        [ -f "$wf" ] || continue
        base="$(basename "$wf")"
        case "$base" in
            *vulkan*) continue ;;
        esac
        if [ ! -f "$APPDIR/usr/plugins/wayland-graphics-integration-client/$base" ]; then
            install -m 0644 "$wf" "$APPDIR/usr/plugins/wayland-graphics-integration-client/$base"
        fi
    done
fi

# Custom AppRun (entries added by linuxdeploy may differ; keep our wrapper which
# sets up the Qt environment and passes arguments through).
install -m 0755 "$ROOT/packaging/AppRun" "$APPDIR/AppRun"

log "Build AppImage"
mkdir -p "$DIST_DIR"
rm -f "$APPIMAGE"
RUNTIME_ARGS=""
if [ -f "$TOOLS_DIR/runtime-x86_64" ]; then
    RUNTIME_ARGS="--runtime-file $TOOLS_DIR/runtime-x86_64"
fi
ARCH=x86_64 "$TOOLS_DIR/appimagetool-x86_64.AppImage" $RUN_APPIMAGE_TOOL \
    --no-appstream $RUNTIME_ARGS "$APPDIR" "$APPIMAGE"
chmod +x "$APPIMAGE"

log "Result"
ls -lh "$APPIMAGE"
echo "$APPIMAGE"
