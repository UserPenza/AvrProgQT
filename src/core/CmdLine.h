// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "AvrdudeConf.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace avrprogqt {

// Port of CmdLine.cs.
struct CmdLineState {
    // Selected programmer / MCU. hasProgrammer / hasMcu mirror "prog != null" / "mcu != null".
    QString programmerId;
    bool hasProgrammer = false;
    QString mcuId;
    bool hasMcu = false;
    QStringList mcuMemoryTypes;

    QString port;
    QString baudRate;
    QString bitClock;

    bool force = false;
    bool disableVerify = false;
    bool disableFlashErase = false;
    bool eraseFlashAndEEPROM = false;
    bool doNotWrite = false;
    int verbosity = 0;
    QString additionalSettings;

    QString flashFile;
    QString flashFileFormat = QStringLiteral("a");
    QString flashFileOperation = QStringLiteral("w");

    QString eepromFile;
    QString eepromFileFormat = QStringLiteral("a");
    QString eepromFileOperation = QStringLiteral("w");

    bool setFuses = false;
    bool setLock = false;
    QString lowFuse;
    QString highFuse;
    QString exFuse;
    QString lockSetting;
};

class CmdLine
{
public:
    struct Generated {
        QString display;   // C#-compatible command line (with quotes, trailing space)
        QStringList args;  // argv tokens for QProcess (no shell quoting)
    };

    static Generated generate(const CmdLineState &s);
    static Generated generateReadSig(const CmdLineState &s);
    static Generated generateReadFusesLock(const CmdLineState &s, const QList<FuseLockType> &types);
    static Generated generateWriteFuses(const CmdLineState &s);
    static Generated generateWriteLock(const CmdLineState &s);
    static Generated generateFlash(const CmdLineState &s);
    static Generated generateEEPROM(const CmdLineState &s);

    // Resolves the AVRDUDE -U format character. For "a" (Auto) the format is
    // chosen by file extension so that Flash uses Intel HEX (.hex) and EEPROM
    // uses raw binary (.eep/.bin); explicit formats are kept unchanged.
    static QString fileFormat(const QString &operation, const QString &format, const QString &file,
                              bool eeprom);

    // Format implied by the file extension (Intel HEX .hex/.ihex, raw .eep/.bin/.raw,
    // S-record .srec/.s19/...). *recognized is false for unknown/no extension, in
    // which case the default (Flash -> i, EEPROM -> r) is returned.
    static QString formatForExtension(const QString &file, bool eeprom,
                                      bool *recognized = nullptr);

    // True when an explicitly selected format contradicts the file extension
    // (e.g. .eep with Intel Hex). "a" (Auto) and unknown extensions never mismatch.
    static bool formatMismatch(const QString &format, const QString &file, bool eeprom,
                               QString *expected = nullptr);

    // True when Flash and EEPROM are configured to use the same file and at least
    // one of them is being read: the second read would overwrite the first file.
    static bool conflictingReadTargets(const CmdLineState &s);
};

} // namespace avrprogqt
