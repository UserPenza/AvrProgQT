// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QString>
#include <QStringList>

namespace avrprogqt::paths {

// Directory of the executable (inside AppImage: <mount>/usr/bin).
QString appDir();

// Directory of the .AppImage file when running from AppImage ($APPIMAGE),
// otherwise the directory of the executable. Writable in AppImage (mounted
// squashfs is read-only), used for portable mode.
QString portableBaseDir();

// True when "portable.txt" with a leading 'Y' exists in portableBaseDir().
bool isPortable();

// Directory with Languages/, bits.xml, presets.xml, icon.png.
QString dataDir();

// Configuration directory (not used in portable mode).
QString configDir();

// Full path of the INI settings file.
QString configFile();

// Full path of the presets file.
QString presetsFile();

// Candidate paths for avrdude.conf in order of preference (existing first).
QString resolveAvrdudeConf(const QString &configured);

// Resolve the avrdude binary. If configured is non-empty it is returned as-is
// (caller checks existence, mirroring AVRDUDESS semantics).
QString resolveAvrdude(const QString &configured);

// Resolve the avr-size binary.
QString resolveAvrSize(const QString &configured);

// Search PATH for an executable file.
QString findInPath(const QString &name);

} // namespace avrprogqt::paths
