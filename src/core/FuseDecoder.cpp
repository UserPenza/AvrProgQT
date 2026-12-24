// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "FuseDecoder.h"

#include <QFileInfo>
#include <QStringList>

namespace avrprogqt {

namespace {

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

int bit(int value, int n)
{
    return (value >> n) & 1;
}

QString L(bool ru, const char *en, const char *ruText)
{
    return QString::fromUtf8(ru ? ruText : en);
}

// Localized "0xNN" hex representation of a byte.
QString hexByte(int value)
{
    return QStringLiteral("0x%1").arg(value, 2, 16, QLatin1Char('0')).toUpper().replace(QLatin1String("0X"), QLatin1String("0x"));
}

QString formatSignature(const QString &sig)
{
    QString out;
    for (int i = 0; i < sig.size(); i += 2) {
        if (!out.isEmpty())
            out += QLatin1Char(' ');
        out += sig.mid(i, 2).toUpper();
    }
    return out;
}

QString formatSize(int bytes)
{
    if (bytes >= 1024 && bytes % 1024 == 0)
        return QStringLiteral("%1 KB").arg(bytes / 1024);
    return QStringLiteral("%1 B").arg(bytes);
}

enum class Family {
    Unknown,
    Tiny13,
    Mega8,
    Mega16_32,
    Mega8535,
    MegaX8,   // ATmega48/88/168 (BODLEVEL in high fuse, BOOTSZ in extended)
    Mega328,  // ATmega328/328P (BODLEVEL in extended fuse, BOOTSZ in high)
};

Family familyForSignature(const QString &sig)
{
    if (sig == QLatin1String("1e9007"))
        return Family::Tiny13;
    if (sig == QLatin1String("1e9307"))
        return Family::Mega8;
    if (sig == QLatin1String("1e9403") || sig == QLatin1String("1e9502"))
        return Family::Mega16_32;
    if (sig == QLatin1String("1e9308"))
        return Family::Mega8535;
    if (sig == QLatin1String("1e9205") || sig == QLatin1String("1e920a") // ATmega48/48P/48PA
        || sig == QLatin1String("1e930a") || sig == QLatin1String("1e930f") // ATmega88/88P/88PA
        || sig == QLatin1String("1e9406") || sig == QLatin1String("1e940b")) // ATmega168/168P/168PA
        return Family::MegaX8;
    if (sig == QLatin1String("1e950f") || sig == QLatin1String("1e9514")
        || sig == QLatin1String("1e9516")) // ATmega328PB
        return Family::Mega328;
    return Family::Unknown;
}

// --- Shared decoders ----------------------------------------------------

QString clockSourceMegaClassic(bool ru, int cksel, int ckopt)
{
    switch (cksel) {
    case 0:
        return L(ru, "External clock", "Внешний тактовый сигнал");
    case 1:
        return L(ru, "Internal RC oscillator 1.0 MHz", "Внутренний RC-генератор 1.0 МГц");
    case 2:
        return L(ru, "Internal RC oscillator 2.0 MHz", "Внутренний RC-генератор 2.0 МГц");
    case 3:
        return L(ru, "Internal RC oscillator 4.0 MHz", "Внутренний RC-генератор 4.0 МГц");
    case 4:
        return L(ru, "Internal RC oscillator 8.0 MHz", "Внутренний RC-генератор 8.0 МГц");
    case 5:
        return L(ru, "External RC oscillator 0.1-0.9 MHz", "Внешний RC-генератор 0.1–0.9 МГц");
    case 6:
        return L(ru, "External RC oscillator 0.9-3.0 MHz", "Внешний RC-генератор 0.9–3.0 МГц");
    case 7:
        return L(ru, "External RC oscillator 3.0-8.0 MHz", "Внешний RC-генератор 3.0–8.0 МГц");
    case 8:
        return L(ru, "External RC oscillator 8.0-12.0 MHz", "Внешний RC-генератор 8.0–12.0 МГц");
    case 9:
        return L(ru, "External low-frequency crystal 32.768 kHz",
                 "Внешний низкочастотный кварц 32.768 кГц");
    default:
        break;
    }
    // 10..15: external crystal/ceramic resonator
    const int range = (cksel >> 1) & 7;
    QString rangeText;
    if (range == 5)
        rangeText = L(ru, "0.4-0.9 MHz (ceramic resonator)", "0.4–0.9 МГц (керамический резонатор)");
    else if (range == 6)
        rangeText = L(ru, "0.9-3.0 MHz", "0.9–3.0 МГц");
    else
        rangeText = L(ru, "3.0-8.0 MHz", "3.0–8.0 МГц");
    if (ckopt == 0 && range != 5)
        rangeText = L(ru, "1.0-8.0 MHz (full swing)", "1.0–8.0 МГц (полный размах)");
    const QString kind = (cksel & 1)
                             ? L(ru, "crystal oscillator", "кварцевый резонатор")
                             : L(ru, "ceramic resonator", "керамический резонатор");
    return L(ru, "External crystal/resonator: ", "Внешний кварц/резонатор: ") + rangeText
           + QStringLiteral(" (") + kind + QLatin1Char(')');
}

QString startUpClassic(bool ru, int sut, bool crystal)
{
    if (crystal) {
        switch (sut) {
        case 0:
            return L(ru, "18 CK, no additional delay", "18 CK, без дополнительной задержки");
        case 1:
            return L(ru, "18 CK + 4.1 ms", "18 CK + 4.1 мс");
        case 2:
            return L(ru, "18 CK + 65 ms", "18 CK + 65 мс");
        default:
            return L(ru, "reserved", "резерв");
        }
    }
    switch (sut) {
    case 0:
        return L(ru, "no additional delay", "без дополнительной задержки");
    case 1:
        return L(ru, "+ 4.1 ms", "+ 4.1 мс");
    case 2:
        return L(ru, "+ 65 ms", "+ 65 мс");
    default:
        return L(ru, "reserved", "резерв");
    }
}

QString clockSourceX8(bool ru, int cksel)
{
    switch (cksel) {
    case 0:
        return L(ru, "External clock", "Внешний тактовый сигнал");
    case 1:
        return L(ru, "Reserved", "Резерв");
    case 2:
        return L(ru, "Internal RC oscillator 8.0 MHz", "Внутренний RC-генератор 8.0 МГц");
    case 3:
        return L(ru, "Internal 128 kHz oscillator", "Внутренний генератор 128 кГц");
    case 4:
    case 5:
        return L(ru, "External low-frequency crystal 32.768 kHz",
                 "Внешний низкочастотный кварц 32.768 кГц");
    case 6:
    case 7:
        return L(ru, "Full swing crystal oscillator 0.4-20 MHz",
                 "Полноразмахный кварцевый генератор 0.4–20 МГц");
    default:
        break;
    }
    // 8..15: low power crystal oscillator
    const int range = (cksel >> 1) & 7;
    QString rangeText;
    switch (range) {
    case 4:
        rangeText = L(ru, "0.4-0.9 MHz", "0.4–0.9 МГц");
        break;
    case 5:
        rangeText = L(ru, "0.9-3.0 MHz", "0.9–3.0 МГц");
        break;
    case 6:
        rangeText = L(ru, "3.0-8.0 MHz", "3.0–8.0 МГц");
        break;
    default:
        rangeText = L(ru, "8.0-16.0 MHz", "8.0–16.0 МГц");
        break;
    }
    const QString kind = (cksel & 1)
                             ? L(ru, "crystal", "кварц")
                             : L(ru, "ceramic resonator", "керамический резонатор");
    return L(ru, "Low power crystal oscillator: ", "Малопотребляющий кварцевый генератор: ")
           + rangeText + QStringLiteral(" (") + kind + QLatin1Char(')');
}

QString startUpX8(bool ru, int sut)
{
    switch (sut) {
    case 0:
        return L(ru, "14 CK, no additional delay", "14 CK, без дополнительной задержки");
    case 1:
        return L(ru, "14 CK + 4 ms", "14 CK + 4 мс");
    case 2:
        return L(ru, "14 CK + 64 ms", "14 CK + 64 мс");
    default:
        return L(ru, "reserved", "резерв");
    }
}

QString bodLevelX8(bool ru, int level)
{
    switch (level) {
    case 7:
        return L(ru, "detector disabled", "детектор выключен");
    case 6:
        return L(ru, "1.8 V", "1.8 В");
    case 5:
        return L(ru, "2.7 V", "2.7 В");
    case 4:
        return L(ru, "4.3 V", "4.3 В");
    default:
        return L(ru, "reserved", "резерв");
    }
}

QString bootSizes(bool ru, int flashBytes, int bootsz)
{
    int sizes[4];
    if (flashBytes <= 4096) {
        sizes[0] = 128; sizes[1] = 256; sizes[2] = 512; sizes[3] = 1024;
    } else if (flashBytes <= 16384) {
        sizes[0] = 128; sizes[1] = 256; sizes[2] = 512; sizes[3] = 1024;
    } else {
        sizes[0] = 256; sizes[1] = 512; sizes[2] = 1024; sizes[3] = 2048;
    }
    const int idx = (bootsz == 3) ? 0 : (bootsz == 2 ? 1 : (bootsz == 1 ? 2 : 3));
    return QStringLiteral("%1 %2").arg(sizes[idx]).arg(L(ru, "words", "слов"));
}

void decodeLock(bool ru, int lock, bool hasBootLock, QStringList &out)
{
    const int lb1 = bit(lock, 0);
    const int lb2 = bit(lock, 1);
    const int mode = (lb2 << 1) | lb1;
    QString modeText;
    switch (mode) {
    case 3:
        modeText = L(ru, "no protection (LB2 LB1 = 11)", "защита отключена (LB2 LB1 = 11)");
        break;
    case 2:
        modeText = L(ru, "further programming of Flash/EEPROM disabled; fuse bits locked (LB2 LB1 = 10)",
                     "дальнейшее программирование Flash/EEPROM запрещено; fuse-биты заблокированы (LB2 LB1 = 10)");
        break;
    case 0:
        modeText = L(ru, "programming and verification of Flash/EEPROM disabled; fuse bits locked (LB2 LB1 = 00)",
                     "программирование и проверка Flash/EEPROM запрещены; fuse-биты заблокированы (LB2 LB1 = 00)");
        break;
    default:
        modeText = L(ru, "reserved (LB2 LB1 = 01)", "резерв (LB2 LB1 = 01)");
        break;
    }
    out << L(ru, "Memory protection (Lock): ", "Защита памяти (Lock): ") + modeText;

    if (hasBootLock) {
        const int blb0 = ((bit(lock, 3)) << 1) | bit(lock, 2); // BLB02 BLB01
        const int blb1 = ((bit(lock, 5)) << 1) | bit(lock, 4); // BLB12 BLB11
        QString blb0Text;
        switch (blb0) {
        case 3:
            blb0Text = L(ru, "no restrictions", "без ограничений");
            break;
        case 2:
            blb0Text = L(ru, "SPM cannot write the application section",
                         "SPM не может писать в прикладную область");
            break;
        case 0:
            blb0Text = L(ru, "SPM cannot write the application section; LPM from boot cannot read it",
                         "SPM не может писать в прикладную область; LPM из загрузчика не читает её");
            break;
        default:
            blb0Text = L(ru, "LPM from boot cannot read the application section",
                         "LPM из загрузчика не может читать прикладную область");
            break;
        }
        QString blb1Text;
        switch (blb1) {
        case 3:
            blb1Text = L(ru, "no restrictions", "без ограничений");
            break;
        case 2:
            blb1Text = L(ru, "SPM cannot write the boot section",
                         "SPM не может писать в загрузочную область");
            break;
        case 0:
            blb1Text = L(ru, "SPM cannot write the boot section; LPM from app cannot read it",
                         "SPM не может писать в загрузочную область; LPM из приложения не читает её");
            break;
        default:
            blb1Text = L(ru, "LPM from app cannot read the boot section",
                         "LPM из приложения не может читать загрузочную область");
            break;
        }
        out << L(ru, "Boot lock 0 (BLB02 BLB01): ", "Защита загрузчика 0 (BLB02 BLB01): ") + blb0Text;
        out << L(ru, "Boot lock 1 (BLB12 BLB11): ", "Защита загрузчика 1 (BLB12 BLB11): ") + blb1Text;
    }
}

QString onOff(bool ru, int value, const char *onEn, const char *offEn, const char *onRu,
              const char *offRu)
{
    return value ? L(ru, offEn, offRu) : L(ru, onEn, onRu);
}

} // namespace

static QString memoryUsageLine(bool ru, const char *labelEn, const char *labelRu,
                               const FuseMemoryUsage &usage, int availableBytes)
{
    QString line = L(ru, labelEn, labelRu) + QStringLiteral(": ");
    if (usage.file.isEmpty() && usage.used < 0)
        return line + L(ru, "no file selected", "файл не выбран");
    if (usage.used < 0)
        return line + L(ru, "size unknown (file missing?)", "размер не определён (файл не найден?)");

    const bool outOfSpace = availableBytes > 0 && usage.used > availableBytes;
    const double percent = availableBytes > 0 ? (static_cast<double>(usage.used) / availableBytes * 100.0)
                                              : 0.0;
    line += QStringLiteral("%1 / %2 B (%3%)")
                .arg(usage.used)
                .arg(availableBytes)
                .arg(QString::number(percent, 'f', 2));
    if (outOfSpace)
        line += L(ru, " [!] exceeds MCU size", " [!] превышает объём МК");
    if (!usage.file.isEmpty())
        line += QStringLiteral(" — ") + QFileInfo(usage.file).fileName();
    return line;
}

QString decodeFuseSettings(const MCU &mcu, const QString &lfuseText, const QString &hfuseText,
                           const QString &efuseText, const QString &lockText,
                           const QString &languageId, const FuseMemoryUsage &flashUsage,
                           const FuseMemoryUsage &eepromUsage)
{
    const bool ru = languageId == QLatin1String("russian") || languageId == QLatin1String("ukraine");
    const Family family = familyForSignature(mcu.signature());

    int lf = 0;
    int hf = 0;
    int ef = 0;
    int lock = 0;
    const bool hasLf = parseHexByte(lfuseText, &lf);
    const bool hasHf = parseHexByte(hfuseText, &hf);
    const bool hasEf = parseHexByte(efuseText, &ef);
    const bool hasLock = parseHexByte(lockText, &lock);

    QStringList out;
    out << L(ru, "Controller: ", "Контроллер: ") + mcu.desc()
               + QStringLiteral(" (") + mcu.id + QLatin1Char(')');
    out << L(ru, "Signature: ", "Сигнатура: ") + formatSignature(mcu.signature());
    out << L(ru, "Flash: ", "Flash: ") + formatSize(mcu.flash())
               + L(ru, ", EEPROM: ", ", EEPROM: ") + formatSize(mcu.eeprom());
    out << QString();

    QString fuseLine = QStringLiteral("Fuse bytes: ");
    if (ru)
        fuseLine = QStringLiteral("Fuse-байты: ");
    fuseLine += QStringLiteral("LFUSE=%1  HFUSE=%2")
                    .arg(hasLf ? hexByte(lf) : QStringLiteral("—"), hasHf ? hexByte(hf) : QStringLiteral("—"));
    if (hasEf)
        fuseLine += QStringLiteral("  EFUSE=%1").arg(hexByte(ef));
    if (hasLock)
        fuseLine += QStringLiteral("  LOCK=%1").arg(hexByte(lock));
    out << fuseLine;

    out << QString();
    out << L(ru, "Memory usage (selected files):", "Занято памяти (выбранные файлы):");
    out << QStringLiteral("  ")
               + memoryUsageLine(ru, "Flash", "Flash", flashUsage, mcu.flash());
    out << QStringLiteral("  ")
               + memoryUsageLine(ru, "EEPROM", "EEPROM", eepromUsage, mcu.eeprom());

    auto addHeader = [&out, ru](const char *en, const char *ruText) {
        out << QString();
        out << L(ru, en, ruText) + QLatin1Char(':');
    };
    auto addLine = [&out](const QString &text) { out << QStringLiteral("  ") + text; };

    if (!hasLf && !hasHf && !hasLock) {
        out << QString();
        out << L(ru, "No fuse values to decode.", "Нет значений fuse для расшифровки.");
        return out.join(QLatin1Char('\n'));
    }

    switch (family) {
    case Family::Tiny13: {
        const int cksel = hasLf ? (lf & 0x03) : -1;
        const int sut = hasLf ? ((lf >> 2) & 0x03) : -1;
        const int ckdiv8 = hasLf ? bit(lf, 4) : -1;
        const int wdton = hasLf ? bit(lf, 5) : -1;
        const int eesave = hasLf ? bit(lf, 6) : -1;
        const int spien = hasLf ? bit(lf, 7) : -1;
        const int rstdisbl = hasHf ? bit(hf, 0) : -1;
        const int bodlevel = hasHf ? ((hf >> 1) & 0x03) : -1;
        const int dwen = hasHf ? bit(hf, 3) : -1;
        const int selfprgen = hasHf ? bit(hf, 4) : -1;

        addHeader("Clock", "Тактирование");
        if (cksel >= 0) {
            static const char *en[] = {
                "External clock", "Internal RC oscillator 4.8 MHz",
                "Internal RC oscillator 9.6 MHz", "Internal 128 kHz oscillator"};
            static const char *ruT[] = {
                "Внешний тактовый сигнал", "Внутренний RC-генератор 4.8 МГц",
                "Внутренний RC-генератор 9.6 МГц", "Внутренний генератор 128 кГц"};
            QString src = L(ru, en[cksel], ruT[cksel]);
            src += QStringLiteral(" (CKSEL=%1)").arg(QString::number(cksel, 2).rightJustified(2, QLatin1Char('0')));
            if ((cksel == 1 || cksel == 2) && ckdiv8 == 0) {
                const double base = cksel == 2 ? 9.6 : 4.8;
                src += L(ru, " -> divided by 8: ", " → с делителем на 8: ")
                       + QString::number(base / 8.0, 'g', 3) + QStringLiteral(" MHz");
            }
            addLine(L(ru, "Source: ", "Источник: ") + src);
        }
        if (ckdiv8 >= 0) {
            addLine(L(ru, "Clock / 8 (CKDIV8): ", "Делитель частоты на 8 (CKDIV8): ")
                    + onOff(ru, ckdiv8, "enabled (clock is divided by 8)", "disabled",
                            "включён (частота делится на 8)", "выключен"));
        }
        if (sut >= 0) {
            static const char *en[] = {"14 CK", "14 CK + 4 ms", "14 CK + 64 ms", "reserved"};
            static const char *ruT[] = {"14 CK", "14 CK + 4 мс", "14 CK + 64 мс", "резерв"};
            addLine(L(ru, "Start-up time (SUT): ", "Время запуска (SUT): ") + L(ru, en[sut], ruT[sut]));
        }
        if (wdton >= 0) {
            addLine(L(ru, "Watchdog (WDTON): ", "Сторожевой таймер (WDTON): ")
                    + onOff(ru, wdton, "always on", "controlled by software (off by default)",
                            "всегда включён", "управляется программно (по умолчанию выключен)"));
        }
        if (eesave >= 0) {
            addLine(L(ru, "EEPROM (EESAVE): ", "EEPROM (EESAVE): ")
                    + onOff(ru, eesave, "preserved on chip erase", "erased with the Flash",
                            "сохраняется при стирании чипа", "стирается вместе с Flash"));
        }
        if (spien >= 0) {
            addLine(L(ru, "ISP programming (SPIEN): ", "ISP-программирование (SPIEN): ")
                    + onOff(ru, spien, "enabled", "DISABLED (only HV programmer can restore)",
                            "разрешено", "ОТКЛЮЧЕНО (восстановление только HV-программатором)"));
        }
        if (rstdisbl >= 0) {
            addLine(L(ru, "RESET (RSTDISBL): ", "Сброс RESET (RSTDISBL): ")
                    + onOff(ru, rstdisbl, "DISABLED (only HV programmer can restore)", "works normally",
                            "ОТКЛЮЧЁН (восстановление только HV-программатором)", "работает штатно"));
        }
        if (dwen >= 0) {
            addLine(L(ru, "debugWIRE (DWEN): ", "debugWIRE (DWEN): ")
                    + onOff(ru, dwen, "ENABLED (ISP unavailable)", "disabled",
                            "ВКЛЮЧЁН (ISP недоступно)", "выключен"));
        }
        if (selfprgen >= 0) {
            addLine(L(ru, "Self-programming (SELFPRGEN): ", "Самопрограммирование (SELFPRGEN): ")
                    + onOff(ru, selfprgen, "enabled", "disabled", "разрешено", "запрещено"));
        }
        if (bodlevel >= 0) {
            static const char *en[] = {"4.3 V", "2.7 V", "1.8 V", "disabled"};
            static const char *ruT[] = {"4.3 В", "2.7 В", "1.8 В", "выключен"};
            addLine(L(ru, "Brown-out level (BODLEVEL): ", "Порог Brown-out (BODLEVEL): ")
                    + L(ru, en[bodlevel], ruT[bodlevel])
                    + QStringLiteral(" (") + QString::number(bodlevel, 2).rightJustified(2, QLatin1Char('0'))
                    + QLatin1Char(')'));
        }
        if (hasLock) {
            addHeader("Lock bits", "Lock-биты");
            decodeLock(ru, lock, false, out);
        }
        break;
    }
    case Family::Mega8:
    case Family::Mega16_32:
    case Family::Mega8535: {
        const int cksel = hasLf ? (lf & 0x0F) : -1;
        const int sut = hasLf ? ((lf >> 4) & 0x03) : -1;
        const int boden = hasLf ? bit(lf, 6) : -1;
        const int bodlevel = hasLf ? bit(lf, 7) : -1;
        const int bootrst = hasHf ? bit(hf, 0) : -1;
        const int bootsz = hasHf ? ((hf >> 1) & 0x03) : -1;
        const int eesave = hasHf ? bit(hf, 3) : -1;
        const int ckopt = hasHf ? bit(hf, 4) : -1;
        const int spien = hasHf ? bit(hf, 5) : -1;
        const int bit6 = hasHf ? bit(hf, 6) : -1;
        const int bit7 = hasHf ? bit(hf, 7) : -1;

        addHeader("Clock", "Тактирование");
        if (cksel >= 0) {
            addLine(L(ru, "Source: ", "Источник: ") + clockSourceMegaClassic(ru, cksel, ckopt >= 0 ? ckopt : 1)
                    + QStringLiteral(" (CKSEL=")
                    + QString::number(cksel, 2).rightJustified(4, QLatin1Char('0')) + QLatin1Char(')'));
        }
        if (sut >= 0) {
            addLine(L(ru, "Start-up time (SUT): ", "Время запуска (SUT): ")
                    + startUpClassic(ru, sut, cksel >= 10));
        }
        if (ckopt >= 0 && cksel >= 10) {
            addLine(L(ru, "CKOPT: ", "CKOPT: ")
                    + onOff(ru, ckopt, "full swing (rail-to-rail)", "low power",
                            "полный размах (rail-to-rail)", "уменьшенный размах"));
        }

        addHeader("Brown-out / Watchdog / EEPROM", "Brown-out / сторожевой таймер / EEPROM");
        if (boden >= 0) {
            QString text = onOff(ru, boden, "enabled", "disabled", "включён", "выключен");
            if (boden == 0 && bodlevel >= 0)
                text += QStringLiteral(" — ")
                        + (bodlevel ? L(ru, "2.7 V", "2.7 В") : L(ru, "4.0 V", "4.0 В"));
            addLine(L(ru, "Brown-out detector (BODEN): ", "Детектор Brown-out (BODEN): ") + text);
        }
        if (bodlevel >= 0) {
            addLine(L(ru, "Brown-out level (BODLEVEL): ", "Порог Brown-out (BODLEVEL): ")
                    + (bodlevel ? L(ru, "2.7 V (BODLEVEL=1)", "2.7 В (BODLEVEL=1)")
                                : L(ru, "4.0 V (BODLEVEL=0)", "4.0 В (BODLEVEL=0)")));
        }
        if (family == Family::Mega8 || family == Family::Mega8535) {
            if (bit6 >= 0) {
                addLine(L(ru, "Watchdog (WDTON): ", "Сторожевой таймер (WDTON): ")
                        + onOff(ru, bit6, "always on", "controlled by software",
                                "всегда включён", "управляется программно"));
            }
        }
        if (eesave >= 0) {
            addLine(L(ru, "EEPROM (EESAVE): ", "EEPROM (EESAVE): ")
                    + onOff(ru, eesave, "preserved on chip erase", "erased with the Flash",
                            "сохраняется при стирании чипа", "стирается вместе с Flash"));
        }

        addHeader("Programming / Reset / Debug / Boot", "Программирование / сброс / отладка / загрузчик");
        if (spien >= 0) {
            addLine(L(ru, "ISP programming (SPIEN): ", "ISP-программирование (SPIEN): ")
                    + onOff(ru, spien, "enabled", "DISABLED (only HV programmer can restore)",
                            "разрешено", "ОТКЛЮЧЕНО (восстановление только HV-программатором)"));
        }
        if (family == Family::Mega16_32) {
            if (bit7 >= 0) {
                addLine(L(ru, "On-Chip Debug (OCDEN): ", "Отладка On-Chip Debug (OCDEN): ")
                        + onOff(ru, bit7, "enabled", "disabled", "включена", "выключена"));
            }
            if (bit6 >= 0) {
                addLine(L(ru, "JTAG interface (JTAGEN): ", "JTAG-интерфейс (JTAGEN): ")
                        + onOff(ru, bit6, "enabled", "disabled", "включён", "выключен"));
            }
        } else if (family == Family::Mega8535) {
            if (bit7 >= 0) {
                addLine(L(ru, "AT90S8535 compatibility (S8535C): ",
                         "Совместимость с AT90S8535 (S8535C): ")
                        + onOff(ru, bit7, "enabled", "disabled", "включена", "выключена"));
            }
        } else {
            if (bit7 >= 0) {
                addLine(L(ru, "RESET (RSTDISBL): ", "Сброс RESET (RSTDISBL): ")
                        + onOff(ru, bit7, "DISABLED (only HV programmer can restore)", "works normally",
                                "ОТКЛЮЧЁН (восстановление только HV-программатором)", "работает штатно"));
            }
        }
        if (bootsz >= 0) {
            addLine(L(ru, "Boot section size (BOOTSZ): ", "Размер загрузочной области (BOOTSZ): ")
                    + bootSizes(ru, mcu.flash(), bootsz));
        }
        if (bootrst >= 0) {
            addLine(L(ru, "Reset vector (BOOTRST): ", "Вектор сброса (BOOTRST): ")
                    + onOff(ru, bootrst, "boot section", "application start (0x0000)",
                            "загрузочная область", "начало прикладной области (0x0000)"));
        }
        if (hasLock) {
            addHeader("Lock bits", "Lock-биты");
            decodeLock(ru, lock, true, out);
        }
        break;
    }
    case Family::MegaX8:
    case Family::Mega328: {
        const bool is328 = family == Family::Mega328;
        const bool isM48 = mcu.signature() == QLatin1String("1e9205")
                           || mcu.signature() == QLatin1String("1e920a");
        const int cksel = hasLf ? (lf & 0x0F) : -1;
        const int sut = hasLf ? ((lf >> 4) & 0x03) : -1;
        const int ckout = hasLf ? bit(lf, 6) : -1;
        const int ckdiv8 = hasLf ? bit(lf, 7) : -1;
        const int rstdisbl = hasHf ? bit(hf, 7) : -1;
        const int dwen = hasHf ? bit(hf, 6) : -1;
        const int spien = hasHf ? bit(hf, 5) : -1;
        const int wdton = hasHf ? bit(hf, 4) : -1;
        const int eesave = hasHf ? bit(hf, 3) : -1;
        const int bootrst = is328 ? (hasHf ? bit(hf, 0) : -1)
                                  : (!isM48 && hasEf ? bit(ef, 0) : -1);
        const int bootsz = is328 ? (hasHf ? ((hf >> 1) & 0x03) : -1)
                                 : (!isM48 && hasEf ? ((ef >> 1) & 0x03) : -1);
        const int bodlevel = is328 ? (hasEf ? (ef & 0x07) : -1)
                                   : (hasHf ? (hf & 0x07) : -1);
        const int selfprgen = isM48 ? (hasEf ? bit(ef, 0) : -1) : -1;

        addHeader("Clock", "Тактирование");
        if (cksel >= 0) {
            QString src = clockSourceX8(ru, cksel);
            src += QStringLiteral(" (CKSEL=")
                   + QString::number(cksel, 2).rightJustified(4, QLatin1Char('0')) + QLatin1Char(')');
            if (cksel == 2 && ckdiv8 == 0)
                src += L(ru, " -> divided by 8: 1.0 MHz", " → с делителем на 8: 1.0 МГц");
            addLine(L(ru, "Source: ", "Источник: ") + src);
        }
        if (ckdiv8 >= 0) {
            addLine(L(ru, "Clock / 8 (CKDIV8): ", "Делитель частоты на 8 (CKDIV8): ")
                    + onOff(ru, ckdiv8, "enabled (clock is divided by 8)", "disabled",
                            "включён (частота делится на 8)", "выключен"));
        }
        if (ckout >= 0) {
            addLine(L(ru, "Clock output (CKOUT): ", "Вывод тактирования (CKOUT): ")
                    + onOff(ru, ckout, "enabled", "disabled", "включён", "выключен"));
        }
        if (sut >= 0) {
            addLine(L(ru, "Start-up time (SUT): ", "Время запуска (SUT): ") + startUpX8(ru, sut));
        }

        addHeader("Brown-out / Watchdog / EEPROM", "Brown-out / сторожевой таймер / EEPROM");
        if (bodlevel >= 0) {
            addLine(L(ru, "Brown-out level (BODLEVEL): ", "Порог Brown-out (BODLEVEL): ")
                    + bodLevelX8(ru, bodlevel) + QStringLiteral(" (")
                    + QString::number(bodlevel, 2).rightJustified(3, QLatin1Char('0')) + QLatin1Char(')'));
        }
        if (wdton >= 0) {
            addLine(L(ru, "Watchdog (WDTON): ", "Сторожевой таймер (WDTON): ")
                    + onOff(ru, wdton, "always on", "controlled by software",
                            "всегда включён", "управляется программно"));
        }
        if (eesave >= 0) {
            addLine(L(ru, "EEPROM (EESAVE): ", "EEPROM (EESAVE): ")
                    + onOff(ru, eesave, "preserved on chip erase", "erased with the Flash",
                            "сохраняется при стирании чипа", "стирается вместе с Flash"));
        }

        addHeader("Programming / Reset / Boot", "Программирование / сброс / загрузчик");
        if (spien >= 0) {
            addLine(L(ru, "ISP programming (SPIEN): ", "ISP-программирование (SPIEN): ")
                    + onOff(ru, spien, "enabled", "DISABLED (only HV programmer can restore)",
                            "разрешено", "ОТКЛЮЧЕНО (восстановление только HV-программатором)"));
        }
        if (dwen >= 0) {
            addLine(L(ru, "debugWIRE (DWEN): ", "debugWIRE (DWEN): ")
                    + onOff(ru, dwen, "ENABLED (ISP unavailable)", "disabled",
                            "ВКЛЮЧЁН (ISP недоступно)", "выключен"));
        }
        if (rstdisbl >= 0) {
            addLine(L(ru, "RESET (RSTDISBL): ", "Сброс RESET (RSTDISBL): ")
                    + onOff(ru, rstdisbl, "DISABLED (only HV programmer can restore)", "works normally",
                            "ОТКЛЮЧЁН (восстановление только HV-программатором)", "работает штатно"));
        }
        if (bootsz >= 0) {
            addLine(L(ru, "Boot section size (BOOTSZ): ", "Размер загрузочной области (BOOTSZ): ")
                    + bootSizes(ru, mcu.flash(), bootsz));
        }
        if (bootrst >= 0) {
            addLine(L(ru, "Reset vector (BOOTRST): ", "Вектор сброса (BOOTRST): ")
                    + onOff(ru, bootrst, "boot section", "application start (0x0000)",
                            "загрузочная область", "начало прикладной области (0x0000)"));
        }
        if (selfprgen >= 0) {
            addLine(L(ru, "Self-programming (SELFPRGEN): ", "Самопрограммирование (SELFPRGEN): ")
                    + onOff(ru, selfprgen, "enabled", "disabled", "разрешено", "запрещено"));
        }
        if (hasLock) {
            addHeader("Lock bits", "Lock-биты");
            decodeLock(ru, lock, true, out);
        }
        break;
    }
    case Family::Unknown:
    default: {
        out << QString();
        out << L(ru,
                 "Detailed decoding is not available for this MCU; raw fuse values:",
                 "Подробная расшифровка для этого МК недоступна; сырые значения fuse:");
        if (hasLf)
            addLine(QStringLiteral("LFUSE = %1").arg(hexByte(lf)));
        if (hasHf)
            addLine(QStringLiteral("HFUSE = %1").arg(hexByte(hf)));
        if (hasEf)
            addLine(QStringLiteral("EFUSE = %1").arg(hexByte(ef)));
        if (hasLock) {
            addLine(QStringLiteral("LOCK = %1").arg(hexByte(lock)));
            decodeLock(ru, lock, false, out);
        }
        break;
    }
    }

    return out.join(QLatin1Char('\n'));
}

} // namespace avrprogqt
