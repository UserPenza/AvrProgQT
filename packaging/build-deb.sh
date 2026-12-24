#!/usr/bin/env bash
# Builds a Debian package (variant D) with a private Qt/AVRDUDE installation
# in /opt/avrprogqt. Depends only on base desktop libraries (no Qt/AVRDUDE
# packages are required on the target system).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${APP_VERSION:-1.1}"
APPDIR="${APPDIR:-$ROOT/build-appimage/AppDir}"
DIST_DIR="${DIST_DIR:-$ROOT/release}"
OUT="$DIST_DIR/avrprogqt_${VERSION}_amd64.deb"

die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }
[ -d "$APPDIR/usr/bin" ] || die "AppDir not found: $APPDIR"
command -v dpkg-deb >/dev/null || die "dpkg-deb is required"
mkdir -p "$DIST_DIR"

STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT

mkdir -p "$STAGE/DEBIAN" \
         "$STAGE/opt/avrprogqt" \
         "$STAGE/usr/bin" \
         "$STAGE/usr/share/applications" \
         "$STAGE/usr/share/icons/hicolor/256x256/apps"

echo "== Stage private installation in /opt/avrprogqt =="
cp -a "$APPDIR/usr" "$STAGE/opt/avrprogqt/"

# Launcher in /usr/bin
cat > "$STAGE/usr/bin/avrprogqt" <<'LAUNCHER'
#!/bin/sh
APPDIR="/opt/avrprogqt"
export APPDIR
export PATH="$APPDIR/usr/bin:$PATH"
export LD_LIBRARY_PATH="$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$APPDIR/usr/plugins${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"
export QT_QPA_PLATFORM_PLUGIN_PATH="$APPDIR/usr/plugins/platforms"
exec "$APPDIR/usr/bin/AvrProgQT" "$@"
LAUNCHER
chmod 0755 "$STAGE/usr/bin/avrprogqt"

# Icon and desktop entry
if [ -f "$ROOT/data/icon.png" ]; then
    install -m 0644 "$ROOT/data/icon.png" \
        "$STAGE/usr/share/icons/hicolor/256x256/apps/avrprogqt.png"
    ICON_PATH="/usr/share/icons/hicolor/256x256/apps/avrprogqt.png"
else
    ICON_PATH="avrprogqt"
fi
cat > "$STAGE/usr/share/applications/avrprogqt.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=AvrProgQT
GenericName=AVR Programmer GUI
Comment=Qt 6 port of AVRDUDESS 2.20 (GUI for AVRDUDE)
Exec=avrprogqt
Icon=$ICON_PATH
Terminal=false
Categories=Development;Electronics;IDE;
Keywords=avr;avrdude;fuse;isp;programmer;mcu;
StartupWMClass=AvrProgQT
StartupNotify=true
DESKTOP
chmod 0644 "$STAGE/usr/share/applications/avrprogqt.desktop"

INSTALLED_SIZE="$(du -sk "$STAGE/opt" | cut -f1)"
cat > "$STAGE/DEBIAN/control" <<CONTROL
Package: avrprogqt
Version: $VERSION
Section: electronics
Priority: optional
Architecture: amd64
Maintainer: serj58penza
Installed-Size: $INSTALLED_SIZE
Depends: libc6 (>= 2.34), libstdc++6, libgcc-s1, libgl1, libegl1, libopengl0, libglx0, libglvnd0, libx11-6, libx11-xcb1, libxcb1, libsm6, libice6, libuuid1, libwayland-client0, libfontconfig1, libfreetype6, libharfbuzz0b, libexpat1, libbz2-1.0, libgpg-error0, zlib1g
Recommends: binutils-avr
Description: AvrProgQT $VERSION - Qt 6 port of AVRDUDESS 2.20 (GUI for AVRDUDE)
 Native Qt 6 GUI for AVRDUDE with AVRDUDE 8.3, avrdude.conf, languages and presets
 bundled privately in /opt/avrprogqt. Does not require Qt or AVRDUDE packages.
CONTROL
chmod 0644 "$STAGE/DEBIAN/control"

# md5sums
(cd "$STAGE" && find . -type f ! -path './DEBIAN/*' -printf '%P\n' | sort | xargs -r md5sum > DEBIAN/md5sums)

echo "== Build .deb =="
rm -f "$OUT"
dpkg-deb --build --root-owner-group "$STAGE" "$OUT"
echo "== Result =="
ls -lh "$OUT"
echo "$OUT"
