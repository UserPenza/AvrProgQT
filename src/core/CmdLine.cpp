// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "CmdLine.h"

#include "PresetData.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>

namespace avrprogqt {

namespace {

class Builder
{
public:
    QString display;
    QStringList args;

    void option(const QString &arg)
    {
        display += QLatin1Char('-') + arg + QLatin1Char(' ');
        args << (QLatin1Char('-') + arg);
    }

    void option(const QString &arg, const QString &val)
    {
        display += QLatin1Char('-') + arg + QLatin1Char(' ') + val + QLatin1Char(' ');
        args << (QLatin1Char('-') + arg) << val;
    }

    // Like C#: appends the raw additional args string to display and parsed tokens to args.
    void additional(const QString &extra)
    {
        if (extra.isEmpty())
            return;
        display += extra + QLatin1Char(' ');
        const QStringList tokens = QProcess::splitCommand(extra);
        args.append(tokens);
    }

    // -U <value>; display quotes the file name like the original, args stay unquoted.
    void upload(const QString &memTypeOp, const QString &file, const QString &operation, const QString &format)
    {
        display += QStringLiteral("-U %1:%2:\"%3\":%4 ")
                       .arg(memTypeOp, operation, file, format);
        args << QStringLiteral("-U") << QStringLiteral("%1:%2:%3:%4").arg(memTypeOp, operation, file, format);
    }

    void mainOptions(const CmdLineState &s, bool addMcu = true)
    {
        if (s.hasProgrammer && !s.programmerId.isEmpty())
            option(QStringLiteral("c"), s.programmerId);

        if (s.hasMcu && !s.mcuId.isEmpty() && addMcu)
            option(QStringLiteral("p"), s.mcuId);

        if (!s.port.isEmpty())
            option(QStringLiteral("P"), s.port);

        if (!s.baudRate.isEmpty())
            option(QStringLiteral("b"), s.baudRate);

        if (!s.bitClock.isEmpty())
            option(QStringLiteral("B"), s.bitClock);

        if (s.force)
            option(QStringLiteral("F"));

        for (int i = 0; i < s.verbosity; ++i)
            option(QStringLiteral("v"));
    }

    void writeFuseLock(FuseLockType type, QString value)
    {
        value = value.trimmed();
        if (value.isEmpty())
            return;
        option(QStringLiteral("U"), QStringLiteral("%1:w:%2:m").arg(fuseLockDescription(type), value));
    }

    void writeFuses(const CmdLineState &s)
    {
        if (!s.hasMcu)
            return;

        const QStringList types = s.mcuMemoryTypes;
        if (types.contains(QStringLiteral("lfuse")))
            writeFuseLock(FuseLockType::Lfuse, s.lowFuse);
        if (types.contains(QStringLiteral("hfuse")))
            writeFuseLock(FuseLockType::Hfuse, s.highFuse);
        if (types.contains(QStringLiteral("efuse")))
            writeFuseLock(FuseLockType::Efuse, s.exFuse);
        if (types.contains(QStringLiteral("fuse")))
            writeFuseLock(FuseLockType::Fuse, s.lowFuse);
    }

    CmdLine::Generated result() const { return {display, args}; }
};

} // namespace

QString CmdLine::formatForExtension(const QString &file, bool eeprom, bool *recognized)
{
    if (recognized)
        *recognized = false;
    const QString suffix = QFileInfo(file.trimmed()).suffix().toLower();
    if (suffix == QLatin1String("hex") || suffix == QLatin1String("ihex")) {
        if (recognized)
            *recognized = true;
        return QStringLiteral("i");
    }
    if (suffix == QLatin1String("srec") || suffix == QLatin1String("s19")
        || suffix == QLatin1String("s28") || suffix == QLatin1String("s37")) {
        if (recognized)
            *recognized = true;
        return QStringLiteral("s");
    }
    if (suffix == QLatin1String("eep") || suffix == QLatin1String("bin")
        || suffix == QLatin1String("raw")) {
        if (recognized)
            *recognized = true;
        return QStringLiteral("r");
    }
    // No/unknown extension: Flash defaults to Intel HEX, EEPROM to raw binary.
    return eeprom ? QStringLiteral("r") : QStringLiteral("i");
}

QString CmdLine::fileFormat(const QString &operation, const QString &format, const QString &file,
                            bool eeprom)
{
    Q_UNUSED(operation);
    if (format != QLatin1String("a"))
        return format;
    return formatForExtension(file, eeprom);
}

bool CmdLine::formatMismatch(const QString &format, const QString &file, bool eeprom,
                             QString *expected)
{
    if (format == QLatin1String("a") || file.trimmed().isEmpty())
        return false;
    bool recognized = false;
    const QString exp = formatForExtension(file, eeprom, &recognized);
    if (expected)
        *expected = exp;
    if (!recognized)
        return false;
    return format != exp;
}

bool CmdLine::conflictingReadTargets(const CmdLineState &s)
{
    const QString flash = s.flashFile.trimmed();
    const QString eeprom = s.eepromFile.trimmed();
    if (flash.isEmpty() || eeprom.isEmpty())
        return false;
    const bool anyRead = s.flashFileOperation == QLatin1String(kFileOpRead)
                         || s.eepromFileOperation == QLatin1String(kFileOpRead);
    if (!anyRead)
        return false;
    const QString f = QDir::cleanPath(QFileInfo(flash).absoluteFilePath());
    const QString e = QDir::cleanPath(QFileInfo(eeprom).absoluteFilePath());
    return f == e;
}

CmdLine::Generated CmdLine::generateReadSig(const CmdLineState &s)
{
    Builder b;
    b.mainOptions(s, false);
    b.additional(s.additionalSettings);
    b.option(QStringLiteral("p"), QStringLiteral("m8"));
    return b.result();
}

CmdLine::Generated CmdLine::generateReadFusesLock(const CmdLineState &s, const QList<FuseLockType> &types)
{
    Builder b;
    b.mainOptions(s);
    b.additional(s.additionalSettings);
    for (FuseLockType t : types)
        b.option(QStringLiteral("U"), QStringLiteral("%1:r:-:h").arg(fuseLockDescription(t)));
    return b.result();
}

CmdLine::Generated CmdLine::generateWriteFuses(const CmdLineState &s)
{
    Builder b;
    b.mainOptions(s);
    b.additional(s.additionalSettings);
    b.writeFuses(s);
    return b.result();
}

CmdLine::Generated CmdLine::generateWriteLock(const CmdLineState &s)
{
    Builder b;
    b.mainOptions(s);
    b.additional(s.additionalSettings);
    b.writeFuseLock(FuseLockType::Lock, s.lockSetting);
    return b.result();
}

CmdLine::Generated CmdLine::generateFlash(const CmdLineState &s)
{
    Builder b;
    b.mainOptions(s);
    if (s.disableVerify)
        b.option(QStringLiteral("V"));
    if (s.disableFlashErase)
        b.option(QStringLiteral("D"));
    if (s.eraseFlashAndEEPROM)
        b.option(QStringLiteral("e"));
    b.additional(s.additionalSettings);
    if (!s.flashFile.isEmpty())
        b.upload(QStringLiteral("flash"), s.flashFile, s.flashFileOperation,
                 fileFormat(s.flashFileOperation, s.flashFileFormat, s.flashFile, false));
    return b.result();
}

CmdLine::Generated CmdLine::generateEEPROM(const CmdLineState &s)
{
    Builder b;
    b.mainOptions(s);
    if (s.disableVerify)
        b.option(QStringLiteral("V"));
    if (s.disableFlashErase)
        b.option(QStringLiteral("D"));
    if (s.eraseFlashAndEEPROM)
        b.option(QStringLiteral("e"));
    b.additional(s.additionalSettings);
    if (!s.eepromFile.isEmpty())
        b.upload(QStringLiteral("eeprom"), s.eepromFile, s.eepromFileOperation,
                 fileFormat(s.eepromFileOperation, s.eepromFileFormat, s.eepromFile, true));
    return b.result();
}

CmdLine::Generated CmdLine::generate(const CmdLineState &s)
{
    Builder b;
    b.mainOptions(s);
    if (s.disableVerify)
        b.option(QStringLiteral("V"));
    if (s.disableFlashErase)
        b.option(QStringLiteral("D"));
    if (s.eraseFlashAndEEPROM)
        b.option(QStringLiteral("e"));
    if (s.doNotWrite)
        b.option(QStringLiteral("n"));
    b.additional(s.additionalSettings);
    if (!s.flashFile.isEmpty())
        b.upload(QStringLiteral("flash"), s.flashFile, s.flashFileOperation,
                 fileFormat(s.flashFileOperation, s.flashFileFormat, s.flashFile, false));
    if (!s.eepromFile.isEmpty())
        b.upload(QStringLiteral("eeprom"), s.eepromFile, s.eepromFileOperation,
                 fileFormat(s.eepromFileOperation, s.eepromFileFormat, s.eepromFile, true));
    if (s.setFuses)
        b.writeFuses(s);
    if (s.setLock)
        b.writeFuseLock(FuseLockType::Lock, s.lockSetting);
    return b.result();
}

} // namespace avrprogqt
