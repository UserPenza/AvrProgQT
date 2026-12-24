// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QString>

namespace avrprogqt {

inline constexpr const char *kFileOpWrite = "w";
inline constexpr const char *kFileOpRead = "r";
inline constexpr const char *kFileOpVerify = "v";

// Port of PresetData (Presets.cs).
struct PresetData {
    PresetData() = default;
    explicit PresetData(const QString &n) : name(n) {}

    QString name;

    QString programmer;
    QString mcu;
    QString port;
    QString baud;
    QString bitclock;
    QString flashFile;
    QString flashFormat = QStringLiteral("a");
    QString flashOp = QStringLiteral("w");
    QString EEPROMFile;
    QString EEPROMFormat = QStringLiteral("a");
    QString EEPROMOp = QStringLiteral("w");
    bool force = false;
    bool disableVerify = false;
    bool disableFlashErase = false;
    bool eraseFlashAndEEPROM = false;
    bool doNotWrite = false;
    QString lfuse;
    QString hfuse;
    QString efuse;
    bool setFuses = false;
    QString lockBits;
    bool setLock = false;
    QString additional;
    int verbosity = 0;

    bool operator==(const PresetData &o) const
    {
        return name == o.name && programmer == o.programmer && mcu == o.mcu && port == o.port
               && baud == o.baud && bitclock == o.bitclock && flashFile == o.flashFile
               && flashFormat == o.flashFormat && flashOp == o.flashOp && EEPROMFile == o.EEPROMFile
               && EEPROMFormat == o.EEPROMFormat && EEPROMOp == o.EEPROMOp && force == o.force
               && disableVerify == o.disableVerify && disableFlashErase == o.disableFlashErase
               && eraseFlashAndEEPROM == o.eraseFlashAndEEPROM && doNotWrite == o.doNotWrite
               && lfuse == o.lfuse && hfuse == o.hfuse && efuse == o.efuse && setFuses == o.setFuses
               && lockBits == o.lockBits && setLock == o.setLock && additional == o.additional
               && verbosity == o.verbosity;
    }
    bool operator!=(const PresetData &o) const { return !(*this == o); }
};

} // namespace avrprogqt
