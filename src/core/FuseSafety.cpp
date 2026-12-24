// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "FuseSafety.h"

namespace avrprogqt {

namespace {

// Returns true and sets *value if the string is a valid hex byte value
// ("0xFF", "FF", "0x6a", ...).
bool parseHexByte(const QString &text, int *value)
{
    QString s = text.trimmed();
    if (s.isEmpty())
        return false;
    if (s.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive))
        s = s.mid(2);
    if (s.isEmpty())
        return false;
    bool ok = false;
    const int v = s.toInt(&ok, 16);
    if (!ok)
        return false;
    *value = v & 0xFF;
    return true;
}

QString criticalFuseKey(const QString &bitName)
{
    if (bitName == QLatin1String("RSTDISBL"))
        return QStringLiteral("_CRIT_RSTDISBL");
    if (bitName == QLatin1String("SPIEN"))
        return QStringLiteral("_CRIT_SPIEN");
    if (bitName == QLatin1String("DWEN"))
        return QStringLiteral("_CRIT_DWEN");
    return QString();
}

void checkByte(const QStringList &bitNames, const QString &valueText, QList<FuseSafetyIssue> &issues)
{
    int value = 0;
    if (!parseHexByte(valueText, &value))
        return;
    if (bitNames.size() != 8)
        return;

    for (int bit = 0; bit < 8; ++bit) {
        const QString name = bitNames.at(bit);
        const QString key = criticalFuseKey(name);
        if (key.isEmpty())
            continue;
        // Most fuse features are active-low (0 = programmed = feature enabled),
        // but SPIEN is an active-low *enable*: 0 = ISP enabled, 1 = ISP disabled.
        const int bitValue = (value >> bit) & 1;
        const bool dangerous = (name == QLatin1String("SPIEN")) ? (bitValue == 1) : (bitValue == 0);
        if (dangerous) {
            FuseSafetyIssue issue {name, key};
            bool duplicate = false;
            for (const FuseSafetyIssue &i : issues) {
                if (i.messageKey == key) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate)
                issues.append(issue);
        }
    }
}

} // namespace

QList<FuseSafetyIssue> checkFuseSafety(const FusesList &fuses, const MCU &mcu, bool checkFuses,
                                       bool checkLock, const QString &lfuse, const QString &hfuse,
                                       const QString &efuse, const QString &lock)
{
    QList<FuseSafetyIssue> issues;
    if (!fuses.contains(mcu.signature()))
        return issues; // bit names unknown for this MCU — nothing to check against

    const FuseBitNames &bits = fuses.get(mcu.signature());
    const QStringList memoryTypes = mcu.memoryTypes();

    if (checkFuses) {
        if (memoryTypes.contains(QStringLiteral("lfuse")) || memoryTypes.contains(QStringLiteral("fuse")))
            checkByte(bits.lfd, lfuse, issues);
        if (memoryTypes.contains(QStringLiteral("hfuse")))
            checkByte(bits.hfd, hfuse, issues);
        if (memoryTypes.contains(QStringLiteral("efuse")))
            checkByte(bits.efd, efuse, issues);
    }

    if (checkLock && memoryTypes.contains(QStringLiteral("lock"))) {
        int value = 0;
        if (parseHexByte(lock, &value) && bits.lbd.size() == 8) {
            bool lockCritical = false;
            for (int bit = 0; bit < 8; ++bit) {
                const QString name = bits.lbd.at(bit);
                if ((name == QLatin1String("LB1") || name == QLatin1String("LB2"))
                    && (value & (1 << bit)) == 0)
                    lockCritical = true;
            }
            if (lockCritical)
                issues.append({QStringLiteral("LB1/LB2"), QStringLiteral("_CRIT_LOCK")});
        }
    }

    return issues;
}

} // namespace avrprogqt
