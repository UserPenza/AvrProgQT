# AvrProgQT

**English** | [Русский](README.ru.md)

[![CI](https://github.com/UserPenza/AvrProgQT/actions/workflows/ci.yml/badge.svg)](https://github.com/UserPenza/AvrProgQT/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/UserPenza/AvrProgQT?sort=semver)](https://github.com/UserPenza/AvrProgQT/releases/latest)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Qt 6.4+](https://img.shields.io/badge/Qt-6.4%2B-41cd52)](https://www.qt.io/)
[![Platform](https://img.shields.io/badge/platform-Linux%20x86--64-lightgrey)](#download)

**AvrProgQT** is a native Qt 6 (C++17) port of [AVRDUDESS 2.20](https://github.com/ZakKemble/AVRDUDESS),
a graphical front-end for [AVRDUDE](https://github.com/avrdudes/avrdude).

It replaces the `mono avrdudess.exe` setup: no Mono/.NET, no network access, and self-contained
Linux x86-64 builds (AppImage, `.deb`, `.run`) with Qt 6 and AVRDUDE 8.3 bundled.

- **Author:** serj58penza
- **Version:** 1.1 · port of AVRDUDESS 2.20
- **License:** GNU GPL v3 (see [`LICENSE`](LICENSE)) · AVRDUDESS source © 2013–2024 Zak Kemble

![AvrProgQT main window](docs/screenshots/main-window.png)

## Contents

- [Features](#features)
- [Differences from the Mono build](#differences-from-the-mono-build)
- [Download](#download)
- [Building from source](#building-from-source)
- [Tests](#tests)
- [Building packages](#building-packages)
- [Command line](#command-line)
- [Settings and data](#settings-and-data)
- [Project structure](#project-structure)
- [License](#license)

## Features

Feature parity with AVRDUDESS 2.20:

- programmer and microcontroller selection (parses AVRDUDE 8.3 `avrdude.conf`: **184 programmers,
  392 MCUs**), port, baud rate, bit clock (for `usbasp` — frequency picked from a list);
- **Flash** and **EEPROM** write/read/verify (HEX, S-record, raw binary, decimal/hex/binary read),
  drag & drop files, memory usage bars and size calculation via `avr-size`;
- **fuse/lock bits**: read, write, bit selector (`bits.xml`), fuse/lock decoding, per-bit help and
  warnings about critical bits, link to a fuse calculator;
- MCU signature auto-detection («Detect»), fuse/lock values parsed from the AVRDUDE log;
- **presets** (`presets.xml` v2.20): selection, manager, import/export, loading a preset from the
  command line;
- **languages** (`Languages/*.xml`, 18 languages including Russian) switchable in the options;
- options: paths to `avrdude`, `avrdude.conf`, `avr-size`, hidden programmers/MCUs, tool tips;
- colourised AVRDUDE output console, command line preview, Stop button;
- fixed main window size, «Fuses & lock bits» and «Options» groups never collapse;
- programmer (184) and MCU (392) drop-downs with a scrollbar: a plain list popup rather than a
  Fusion-style menu popup, with the «Detect» button right next to the MCU list;
- in «Options»: auto-fill of `avrdude.conf` next to the chosen binary, a «Clear paths» button, and
  automatic fallback to the bundled/auto-detected `avrdude`/`avrdude.conf`/`avr-size` when a path is
  wrong or the binary is unsuitable (with a warning in the console);
- the «Additional command line args» block sits right above the command line preview.

## Differences from the Mono build

- **no update check** — no code, menu, settings or `Qt6::Network` dependency; the application never
  opens network connections;
- configuration is stored in **QSettings INI** (`~/.config/AvrProgQT/AvrProgQT.conf`) instead of
  `config.xml` from v2.20; the old `config.xml` is not imported (the format was changed on purpose);
- `avrdude`/`avrdude.conf`/`avr-size` are auto-detected, including the copies bundled inside the AppImage;
- robust AVRDUDE 8.2+ version parsing (`avrdude version 8.3 https://...`) and the read-format «Auto»
  fix (`a` → `i`) — both Linux fixes from the v2.20 patch are ported;
- system fonts (no Liberation/fontconfig patches), native Qt 6 look.

## Download

Ready-to-run builds are published in [Releases](https://github.com/UserPenza/AvrProgQT/releases/latest).
They require no Qt, AVRDUDE or Mono installation — only the base desktop libraries
(Mesa GL/EGL, X11/xcb, fontconfig/freetype/harfbuzz, libstdc++).

| File | Purpose |
|---|---|
| `AvrProgQT-1.1-x86_64-debian12.AppImage` | AppImage built on **Debian 12** (Qt 6.4.2, glibc ≤ 2.35) — universal: Debian 12/13, Arch; recommended |
| `AvrProgQT-1.1-x86_64-debian13.AppImage` | AppImage built on **Debian 13** (Qt 6.12.1) — for Debian 13/Arch; needs a newer glibc and will not start on Debian 12 |
| `avrprogqt` | wrapper: launches the AppImage (prefers `-debian12`) and falls back to `--appimage-extract-and-run` without FUSE |
| `AvrProgQT-1.1-x86_64.run` | self-extracting launcher: no FUSE needed, only `sh`, `tar`, `gzip`; extracts to `~/.cache/avrprogqt/1.1` |
| `avrprogqt_1.1_amd64.deb` | `.deb` with private Qt/AVRDUDE in `/opt/avrprogqt` + `/usr/bin/avrprogqt`, `.desktop`, icon; `Depends` — base desktop libraries only |
| `SHA256SUMS` | checksums of all artifacts |

```bash
# AppImage (requires libfuse2)
chmod +x AvrProgQT-1.1-x86_64-debian12.AppImage
./AvrProgQT-1.1-x86_64-debian12.AppImage

# AppImage without FUSE
./AvrProgQT-1.1-x86_64-debian12.AppImage --appimage-extract-and-run

# Self-extracting launcher
./AvrProgQT-1.1-x86_64.run

# .deb with private Qt/AVRDUDE
sudo dpkg -i avrprogqt_1.1_amd64.deb && avrprogqt
```

Verify the checksums:

```bash
sha256sum -c SHA256SUMS
```

Inside the AppImage the bundled `avrdude` and `avrdude.conf` are found automatically;
`avr-size` is taken from `PATH` (package `binutils-avr`) and is optional.

## Building from source

Requirements: Linux x86-64 (tested on Debian 12/13 and Ubuntu 24.04), **Qt 6.4+** with the Widgets and
Xml modules, CMake ≥ 3.16, Ninja or make, a C++17 compiler (g++ 11+).

> The repository uses the git **SHA-256** object format — cloning requires git ≥ 2.29.

### Debian / Ubuntu

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-base-dev-tools \
    libgl1-mesa-dev libxkbcommon-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/AvrProgQT
```

Debian 11 and Ubuntu 22.04 ship Qt older than 6.4 — use the Qt Online Installer (below).

### Fedora

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/AvrProgQT
```

### Arch Linux

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/AvrProgQT
```

### Qt Online Installer (any distribution)

If Qt 6.4+ is installed via the Qt Online Installer, point CMake at its prefix:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$HOME/Qt/6.8.0/gcc_64"   # use your Qt version
cmake --build build
./build/AvrProgQT
```

### Installing

```bash
cmake --install build --prefix ~/.local    # or --prefix /usr/local (with sudo)
~/.local/bin/AvrProgQT                     # add ~/.local/bin to PATH if needed
```

Installs `bin/AvrProgQT`, resources in `share/AvrProgQT/` (`Languages/`, `bits.xml`, `presets.xml`,
icon), a `.desktop` entry and an icon in `hicolor`.

CMake options:

| Option | Purpose |
|---|---|
| `-DCMAKE_PREFIX_PATH=<path>` | Qt 6 prefix (not needed for system Qt) |
| `-DCMAKE_INSTALL_PREFIX=<path>` | install prefix for `cmake --install` (see also `--prefix`) |
| `-DAVRPROGQT_BUILD_TESTS=ON\|OFF` | build the Qt Test suite (default: ON) |
| `-DAVRPROGQT_SANITIZE=ON` | build with AddressSanitizer + UBSan |

### Runtime requirements

- **AVRDUDE 8.x** (`avrdude` and `avrdude.conf`) is not bundled into a source build. Install it from
  your distribution (`sudo apt install avrdude`) or set the path in the application options; auto-detection
  looks for `avrdude` in `PATH`, `avrdude.conf` in `/etc/avrdude.conf`, `/usr/local/etc/avrdude.conf`
  and next to the application binary.
- `avr-size` (package `binutils-avr` / `avr-binutils`) is optional and used for memory usage figures.

### Verification

```bash
QT_QPA_PLATFORM=offscreen ./build/AvrProgQT --version
QT_QPA_PLATFORM=offscreen ./build/AvrProgQT --print-summary   # AVRDUDE version, 184/392
```

The build uses `-Wall -Wextra -Wpedantic -Werror`; it was tested with g++. Other compilers may emit
new warnings — reports are welcome.

## Tests

The repository contains 12 Qt Test suites: core, `avrdude.conf` parser, command line generator,
localisation, presets, settings, `avr-size`, `AvrdudeRunner`, fuse bits and their decoder, resource
paths, UI scenarios and an optional hardware test.

```bash
ctest --test-dir build --output-on-failure      # 12 suites, ~6 s
./scripts/check.sh                             # Release + ASan/UBSan + smoke, all in one
./tests/scripts/smoke_fake_avrdude.sh          # smoke test with a fake avrdude
```

If Qt is not in the system prefix: `QT_PREFIX=~/Qt/6.8.0/gcc_64 ./scripts/check.sh`.
No programmer is required: the tests use the `tests/scripts/fake-avrdude` and `fake-avr-size` stubs,
the reference `tests/data/avrdude.conf` and the `QT_QPA_PLATFORM=offscreen` platform plugin.

Hardware acceptance test (real USBasp + ATtiny13; skipped by default):

```bash
AVRPROGQT_HW_TEST=1 AVRPROGQT_HW_FIRMWARE=/path/to/attiny13_flash.hex ./build/tests/test_hw
```

Lock bits are only read, never written.

## Building packages

The artifacts from [Releases](#download) are built with the scripts in `packaging/`.

### AppImage

```bash
AVRDUDE_SRC_DIR=/path/to/avrdude-8.3 ./packaging/build-appimage.sh
# result: release/AvrProgQT-1.1-x86_64.AppImage (~33 MB)
```

The script builds the Release binary, downloads `linuxdeploy`, `linuxdeploy-plugin-qt` and `appimagetool`
into `tools/` (once), assembles an `AppDir` with Qt and AVRDUDE inside and packs the AppImage.
Environment variables:

| Variable | Purpose | Default |
|---|---|---|
| `QT_PREFIX` | Qt 6 prefix | detected via `qmake6` (system Qt — `/usr`) |
| `AVRDUDE_SRC_DIR` | directory with `bin/avrdude`, `etc/avrdude.conf`, `LICENSE.txt` (unpacked AVRDUDE tarball) | derived from `avrdude` in `PATH` |
| `AVRDUDE_VERSION` | required AVRDUDE version | any (logged) |
| `APP_VERSION` | application version | `1.1` |
| `APPIMAGE_SUFFIX` | file name suffix (e.g. `-debian12`) | empty |

Without FUSE the script enables `APPIMAGE_EXTRACT_AND_RUN=1` itself.

### Self-extracting `.run` and `.deb`

They reuse the `AppDir` produced by the AppImage step:

```bash
APPDIR=build-appimage/AppDir ./packaging/build-run.sh    # release/AvrProgQT-1.1-x86_64.run
APPDIR=build-appimage/AppDir ./packaging/build-deb.sh    # release/avrprogqt_1.1_amd64.deb (needs dpkg-deb)
```

### All artifacts on a clean Debian 12 (Docker)

```bash
AVRDUDE_SRC_DIR=/path/to/avrdude-8.3 ./scripts/build-debian12-docker.sh
```

The Docker image (`packaging/docker/debian12.Dockerfile`) provides Qt 6.4.2 from Debian 12 and
`binutils-avr`; host libraries are never touched.

## Command line

```
AvrProgQT [preset] [--log-to-stdout] [--print-summary] [--quit-after <ms>]
```

- `preset` — preset name from `presets.xml` to load at startup (unknown name → `Default`);
- `--help`, `--version` — usage and version;
- `--log-to-stdout` — mirror the console to stdout;
- `--print-summary` — print a summary (`version`, `programmers`, `mcus`, `binary`, `config`, `data`) and exit;
- `--quit-after <ms>` — exit after N ms (diagnostics).

## Settings and data

- Configuration: `QSettings` INI — `$XDG_CONFIG_HOME/AvrProgQT/AvrProgQT.conf`
  (usually `~/.config/AvrProgQT/AvrProgQT.conf`). Keys: `version`, `toolTips`, `avrdudeLoc`,
  `avrdudeConfLoc`, `avrSizeLoc`, `language`, `usePreviousSettings`, `hiddenMCUs`, `hiddenProgrammers`,
  `window/{x,y,width,height}`, group `previousSettings/*`. A corrupt INI file does not break startup:
  it is moved aside as `*.corrupt` and settings start from scratch.
- Portable mode: if a `portable.txt` starting with `Y` sits next to the binary (or `.AppImage`), settings
  go to `AvrProgQT.ini` and presets to `presets.xml` next to the application.
- Presets: `~/.config/AvrProgQT/presets.xml`; on first run the defaults are copied from
  `data/presets.xml` (v2.20 format, compatible with AVRDUDESS).
- Resources (`Languages/`, `bits.xml`, `presets.xml`, `icon.png`) live in `data/`, and inside the
  AppImage in `usr/share/AvrProgQT/`.

## Project structure

```
src/core/   — UI-independent core: AvrdudeConf, CmdLine, AvrdudeRunner, AvrSize,
              Language, Log, Paths, PresetData/Presets, Settings, Fuses, FuseBitInfo,
              FuseDecoder, FuseSafety, Version
src/ui/     — MainWindow, FuseSelectorDialog, FuseSummaryDialog, OptionsDialog,
              PresetManagerDialog, AboutDialog, EnterTextDialog, UsageBar, UiHelpers
src/app/    — main.cpp (CLI, initialisation)
data/       — languages, bits.xml, presets.xml, icon (copied from AVRDUDESS 2.20, GPL v3)
tests/      — Qt Test suites, reference avrdude.conf, fake-avrdude/fake-avr-size stubs, smoke script
packaging/  — AppRun, .desktop, build-appimage.sh, build-run.sh, build-deb.sh, launcher.sh,
              docker/debian12.Dockerfile
scripts/    — check.sh (full verification), build-debian12-docker.sh
docs/       — screenshots
```

## License

GNU General Public License v3.0 — see [`LICENSE`](LICENSE). AvrProgQT is a port of AVRDUDESS
(© 2013–2024 Zak Kemble, GPL v3). AVRDUDE bundled in the prebuilt packages is distributed under
GPL v2 (see `usr/share/avrdude/LICENSE.txt` inside the AppImage).
