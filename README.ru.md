# AvrProgQT

[English](README.md) | **Русский**

> Это русский перевод [английской версии](README.md); при расхождениях приоритет у неё.

[![CI](https://github.com/UserPenza/AvrProgQT/actions/workflows/ci.yml/badge.svg)](https://github.com/UserPenza/AvrProgQT/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/UserPenza/AvrProgQT?sort=semver)](https://github.com/UserPenza/AvrProgQT/releases/latest)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Qt 6.4+](https://img.shields.io/badge/Qt-6.4%2B-41cd52)](https://www.qt.io/)
[![Platform](https://img.shields.io/badge/platform-Linux%20x86--64-lightgrey)](#скачать)

**AvrProgQT** — нативный Qt 6 (C++17) порт [AVRDUDESS 2.20](https://github.com/ZakKemble/AVRDUDESS),
графической оболочки для [AVRDUDE](https://github.com/avrdudes/avrdude).

*AvrProgQT is a native Qt 6 (C++17) port of AVRDUDESS 2.20, a GUI for AVRDUDE. It replaces the
Mono/.NET build with a single self-contained Linux x86-64 application (AppImage, .deb, .run) that
bundles Qt 6 and AVRDUDE 8.3. See [Releases](https://github.com/UserPenza/AvrProgQT/releases/latest)
for ready-to-run binaries.*

- **Автор:** serj58penza
- **Версия:** 1.1 · порт AVRDUDESS 2.20
- **Лицензия:** GNU GPL v3 (см. [`LICENSE`](LICENSE)) · исходный код AVRDUDESS © 2013–2024 Zak Kemble

![Главное окно AvrProgQT](docs/screenshots/main-window.png)

## Содержание

- [Возможности](#возможности)
- [Отличия от Mono-версии](#отличия-от-mono-версии)
- [Скачать](#скачать)
- [Сборка из исходников](#сборка-из-исходников)
- [Тесты](#тесты)
- [Сборка пакетов](#сборка-пакетов)
- [Командная строка](#командная-строка)
- [Настройки и данные](#настройки-и-данные)
- [Структура проекта](#структура-проекта)
- [Лицензия](#лицензия)

## Возможности

Функциональный паритет с AVRDUDESS 2.20:

- выбор программатора и микроконтроллера (парсинг `avrdude.conf` 8.3: **184 программатора, 392 MCU**),
  порт, baud rate, bit clock (для `usbasp` — выбор частоты из списка);
- запись/чтение/верификация **Flash** и **EEPROM** (HEX, S-record, raw binary, decimal/hex/binary read),
  drag & drop файлов, индикаторы заполнения памяти и подсчёт размера через `avr-size`;
- **fuse/lock bits**: чтение, запись, битовый селектор (`bits.xml`), расшифровка fuse/lock, справка
  по битам и предупреждение о критических битах, ссылка на fuse-calculator;
- автопоиск сигнатуры МК («Detect»), чтение fuse/lock из лога AVRDUDE;
- **пресеты** (`presets.xml` v2.20): выбор, менеджер, импорт/экспорт, загрузка пресета аргументом
  командной строки;
- **языки** (`Languages/*.xml`, 18 языков, включая русский) с переключением в опциях;
- опции: пути к `avrdude`, `avrdude.conf`, `avr-size`, скрытые программаторы/MCU, подсказки;
- консоль вывода AVRDUDE с цветами, предпросмотр командной строки, кнопка Stop;
- фиксированный размер главного окна, группы «Fuses & lock bits» и «Options» не сжимаются;
- выпадающие списки программаторов (184) и МК (392) с прокруткой: обычный list-popup со
  скроллбаром (а не menu-подобный popup стиля Fusion), кнопка «Detect» — рядом со списком МК;
- в «Опциях»: автоподстановка `avrdude.conf` рядом с выбранным бинарником, кнопка «Очистить пути»,
  автоматический возврат к встроенному/автоопределённому `avrdude`/`avrdude.conf`/`avr-size`
  при неверном пути или неподходящем бинарнике (с предупреждением в консоли);
- блок «Additional command line args» расположен непосредственно над предпросмотром командной строки.

## Отличия от Mono-версии

- **нет проверки обновлений** — нет кода, меню, настроек и зависимости `Qt6::Network`; приложение
  не открывает сетевых соединений;
- конфигурация хранится в **QSettings INI** (`~/.config/AvrProgQT/AvrProgQT.conf`), а не в `config.xml`
  v2.20; совместимость со старым `config.xml` не поддерживается (формат сознательно заменён);
- `avrdude`/`avrdude.conf`/`avr-size` автоопределяются, включая встроенные в AppImage копии;
- устойчивый разбор версии AVRDUDE 8.2+ (`avrdude version 8.3 https://...`) и фикс чтения с форматом
  «Авто» (`a` → `i`) — оба Linux-фикса из патча v2.20 перенесены;
- системные шрифты (без патчей Liberation/fontconfig), нативный вид Qt 6.

## Скачать

Готовые сборки — в разделе [Releases](https://github.com/UserPenza/AvrProgQT/releases/latest).
Они не требуют установки Qt, AVRDUDE или Mono — только базовые библиотеки десктопа
(Mesa GL/EGL, X11/xcb, fontconfig/freetype/harfbuzz, libstdc++).

| Файл | Назначение |
|---|---|
| `AvrProgQT-1.1-x86_64-debian12.AppImage` | AppImage, собранный на **Debian 12** (Qt 6.4.2, glibc ≤ 2.35) — универсальный: Debian 12/13, Arch; рекомендуется по умолчанию |
| `AvrProgQT-1.1-x86_64-debian13.AppImage` | AppImage, собранный на **Debian 13** (Qt 6.12.1) — для Debian 13/Arch; требует более новую glibc и на Debian 12 не запустится |
| `avrprogqt` | обёртка: запускает AppImage (приоритет — `-debian12`), а без FUSE — с `--appimage-extract-and-run` |
| `AvrProgQT-1.1-x86_64.run` | самораспаковывающийся лаунчер: FUSE не нужен, нужны только `sh`, `tar`, `gzip`; распаковка в `~/.cache/avrprogqt/1.1` |
| `avrprogqt_1.1_amd64.deb` | `.deb` с приватным Qt/AVRDUDE в `/opt/avrprogqt` + `/usr/bin/avrprogqt`, `.desktop`, иконка; `Depends` — только базовые библиотеки десктопа |
| `SHA256SUMS` | контрольные суммы всех артефактов |

```bash
# AppImage (нужен libfuse2)
chmod +x AvrProgQT-1.1-x86_64-debian12.AppImage
./AvrProgQT-1.1-x86_64-debian12.AppImage

# AppImage без FUSE
./AvrProgQT-1.1-x86_64-debian12.AppImage --appimage-extract-and-run

# Самораспаковывающийся лаунчер
./AvrProgQT-1.1-x86_64.run

# .deb с приватным Qt/AVRDUDE
sudo dpkg -i avrprogqt_1.1_amd64.deb && avrprogqt
```

Проверка контрольных сумм:

```bash
sha256sum -c SHA256SUMS
```

Внутри AppImage приложение находит встроенные `avrdude` и `avrdude.conf` автоматически;
`avr-size` берётся из `PATH` (пакет `binutils-avr`), его отсутствие не критично.

## Сборка из исходников

Requirements: Linux x86-64 (проверено на Debian 12/13 и Ubuntu 24.04), **Qt 6.4+** с модулями
Widgets и Xml, CMake ≥ 3.16, Ninja или make, компилятор с C++17 (g++ 11+).

> Репозиторий хранится в формате объектов git **SHA-256** — для клонирования нужен git ≥ 2.29.

### Debian / Ubuntu

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-base-dev-tools \
    libgl1-mesa-dev libxkbcommon-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/AvrProgQT
```

В Debian 11 и Ubuntu 22.04 системный Qt старше 6.4 — используйте Qt Online Installer (ниже).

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

### Qt Online Installer (любой дистрибутив)

Если нужный Qt 6.4+ установлен через Qt Online Installer, укажите его префикс:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$HOME/Qt/6.8.0/gcc_64"   # подставьте свою версию Qt
cmake --build build
./build/AvrProgQT
```

### Установка в систему

```bash
cmake --install build --prefix ~/.local    # или --prefix /usr/local (с sudo)
~/.local/bin/AvrProgQT                     # при необходимости добавьте ~/.local/bin в PATH
```

Устанавливается `bin/AvrProgQT`, ресурсы в `share/AvrProgQT/` (`Languages/`, `bits.xml`,
`presets.xml`, иконка), ярлык `.desktop` и иконка в `hicolor`.

Опции CMake:

| Опция | Назначение |
|---|---|
| `-DCMAKE_PREFIX_PATH=<путь>` | префикс Qt 6 (для системного Qt можно не задавать) |
| `-DCMAKE_INSTALL_PREFIX=<путь>` | куда ставить при `cmake --install` (см. также `--prefix`) |
| `-DAVRPROGQT_SANITIZE=ON` | сборка с AddressSanitizer + UBSan |

### Что нужно во время работы

- **AVRDUDE 8.x** (`avrdude` и `avrdude.conf`) — в сборку не входит. Поставьте пакетом
  (`sudo apt install avrdude`) или укажите путь в «Опциях» приложения; автоматически ищутся
  `avrdude` в `PATH` и `avrdude.conf` в `/etc/avrdude.conf`, `/usr/local/etc/avrdude.conf`,
  а также рядом с бинарником приложения.
- `avr-size` (пакет `binutils-avr` / `avr-binutils`) — необязательно, используется для подсчёта
  занятого размера памяти.

### Проверка

```bash
QT_QPA_PLATFORM=offscreen ./build/AvrProgQT --version
QT_QPA_PLATFORM=offscreen ./build/AvrProgQT --print-summary   # версия AVRDUDE, 184/392
```

Сборка идёт с `-Wall -Wextra -Wpedantic -Werror`; проверялся компилятор g++. Для других компиляторов
возможны новые предупреждения — сообщения о них приветствуются.

## Тесты

В репозитории 12 наборов Qt Test: ядро, парсер `avrdude.conf`, генератор командной строки,
локализация, пресеты, настройки, `avr-size`, `AvrdudeRunner`, fuse-биты и их декодер, пути ресурсов,
UI-сценарии и опциональный аппаратный тест.

```bash
ctest --test-dir build --output-on-failure      # 12 наборов, ~6 с
./scripts/check.sh                             # Release + ASan/UBSan + smoke целиком
./tests/scripts/smoke_fake_avrdude.sh          # smoke с подставным avrdude
```

Если Qt не в системном префиксе: `QT_PREFIX=~/Qt/6.8.0/gcc_64 ./scripts/check.sh`.
Программатор не нужен: используются заглушки `tests/scripts/fake-avrdude` и `fake-avr-size`,
эталонный `tests/data/avrdude.conf` и платформа `QT_QPA_PLATFORM=offscreen`.

Аппаратная приёмка (реальный USBasp + ATtiny13; по умолчанию пропускается):

```bash
AVRPROGQT_HW_TEST=1 AVRPROGQT_HW_FIRMWARE=/path/to/attiny13_flash.hex ./build/tests/test_hw
```

Запись lock bits не выполняется — только чтение.

## Сборка пакетов

Готовые артефакты из раздела [Releases](#скачать) собираются скриптами из `packaging/`.

### AppImage

```bash
AVRDUDE_SRC_DIR=/path/to/avrdude-8.3 ./packaging/build-appimage.sh
# результат: release/AvrProgQT-1.1-x86_64.AppImage (~33 МБ)
```

Скрипт собирает Release-бинарник, скачивает `linuxdeploy`, `linuxdeploy-plugin-qt` и `appimagetool`
в `tools/` (один раз), собирает `AppDir` с Qt и AVRDUDE внутри и упаковывает AppImage.
Переменные окружения:

| Переменная | Назначение | По умолчанию |
|---|---|---|
| `QT_PREFIX` | префикс Qt 6 | определяется через `qmake6` (системный Qt — `/usr`) |
| `AVRDUDE_SRC_DIR` | каталог с `bin/avrdude`, `etc/avrdude.conf`, `LICENSE.txt` (распакованный тарбол AVRDUDE) | определяется по `avrdude` из `PATH` |
| `AVRDUDE_VERSION` | требуемая версия AVRDUDE | любая (выводится в лог) |
| `APP_VERSION` | версия приложения | `1.1` |
| `APPIMAGE_SUFFIX` | суффикс имени (например `-debian12`) | пусто |

Без FUSE в системе скрипт сам включает `APPIMAGE_EXTRACT_AND_RUN=1`.

### Самораспаковывающийся `.run` и `.deb`

Используют уже собранный `AppDir`:

```bash
APPDIR=build-appimage/AppDir ./packaging/build-run.sh    # release/AvrProgQT-1.1-x86_64.run
APPDIR=build-appimage/AppDir ./packaging/build-deb.sh    # release/avrprogqt_1.1_amd64.deb (нужен dpkg-deb)
```

### Все артефакты в чистом окружении Debian 12 (Docker)

```bash
AVRDUDE_SRC_DIR=/path/to/avrdude-8.3 ./scripts/build-debian12-docker.sh
```

Docker-образ (`packaging/docker/debian12.Dockerfile`) содержит Qt 6.4.2 из Debian 12 и `binutils-avr`;
хостевые библиотеки не затрагиваются.

## Командная строка

```
AvrProgQT [preset] [--log-to-stdout] [--print-summary] [--quit-after <ms>]
```

- `preset` — имя пресета из `presets.xml` для загрузки при старте (неизвестное имя → `Default`);
- `--help`, `--version` — справка и версия;
- `--log-to-stdout` — дублировать консоль в stdout;
- `--print-summary` — вывести сводку (`version`, `programmers`, `mcus`, `binary`, `config`, `data`) и выйти;
- `--quit-after <ms>` — автозавершение через N мс (диагностика).

## Настройки и данные

- Конфигурация: `QSettings` INI — `$XDG_CONFIG_HOME/AvrProgQT/AvrProgQT.conf`
  (обычно `~/.config/AvrProgQT/AvrProgQT.conf`). Ключи: `version`, `toolTips`, `avrdudeLoc`,
  `avrdudeConfLoc`, `avrSizeLoc`, `language`, `usePreviousSettings`, `hiddenMCUs`, `hiddenProgrammers`,
  `window/{x,y,width,height}`, группа `previousSettings/*`. Битый INI-файл не ломает запуск:
  он сохраняется как `*.corrupt`, настройки начинаются с чистого листа.
- Portable-режим: если рядом с бинарником (или `.AppImage`) лежит `portable.txt`, начинающийся с `Y`,
  настройки пишутся в `AvrProgQT.ini`, пресеты — в `presets.xml` рядом с приложением.
- Пресеты: `~/.config/AvrProgQT/presets.xml`; при первом запуске копируются пресеты по умолчанию из
  `data/presets.xml` (формат v2.20, совместим с AVRDUDESS).
- Ресурсы (`Languages/`, `bits.xml`, `presets.xml`, `icon.png`) лежат в `data/`, а в AppImage —
  в `usr/share/AvrProgQT/`.

## Структура проекта

```
src/core/   — ядро без зависимости от UI: AvrdudeConf, CmdLine, AvrdudeRunner, AvrSize,
              Language, Log, Paths, PresetData/Presets, Settings, Fuses, FuseBitInfo,
              FuseDecoder, FuseSafety, Version
src/ui/     — MainWindow, FuseSelectorDialog, FuseSummaryDialog, OptionsDialog,
              PresetManagerDialog, AboutDialog, EnterTextDialog, UsageBar, UiHelpers
src/app/    — main.cpp (CLI, инициализация)
data/       — языки, bits.xml, presets.xml, иконка (копии из AVRDUDESS 2.20, GPL v3)
tests/      — Qt Test наборы, эталонный avrdude.conf, заглушки fake-avrdude/fake-avr-size, smoke-скрипт
packaging/  — AppRun, .desktop, build-appimage.sh, build-run.sh, build-deb.sh, launcher.sh,
              docker/debian12.Dockerfile
scripts/    — check.sh (полная проверка), build-debian12-docker.sh
docs/       — скриншоты
```

## Лицензия

GNU General Public License v3.0 — см. [`LICENSE`](LICENSE). AvrProgQT является портом AVRDUDESS
(© 2013–2024 Zak Kemble, GPL v3). Встроенный в готовые сборки AVRDUDE распространяется под GPL v2
(см. `usr/share/avrdude/LICENSE.txt` внутри AppImage).
