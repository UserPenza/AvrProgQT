// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "AvrdudeConf.h"

#include <QString>

namespace avrprogqt {

// Occupied program memory size for a Flash/EEPROM file (from avr-size).
struct FuseMemoryUsage {
    int used = -1;   // occupied bytes; -1 = size unknown / not measured
    QString file;    // path of the selected file (empty = no file selected)
};

// Decodes fuse/lock byte values into a human-readable description of the MCU
// configuration: controller name, clock source, clock divider, watchdog,
// write protection, brown-out level and other settings.
//
// Detailed datasheet-based decoding is implemented for ATtiny13, ATmega8,
// ATmega16/32, ATmega8535, ATmega48/88/168 and ATmega328/328P. For other MCUs
// a generic bit-name listing from bits.xml is produced (if available).
//
// languageId is the current language file name ("russian", "english", ...);
// Russian is used for russian/ukraine, English otherwise.
QString decodeFuseSettings(const MCU &mcu, const QString &lfuse, const QString &hfuse,
                           const QString &efuse, const QString &lock, const QString &languageId,
                           const FuseMemoryUsage &flashUsage = FuseMemoryUsage(),
                           const FuseMemoryUsage &eepromUsage = FuseMemoryUsage());

} // namespace avrprogqt
