// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "FuseBitInfo.h"

#include <QStringList>

namespace avrprogqt {

namespace {

struct Entry {
    const char *name;
    const char *en;      // short title (English)
    const char *ru;      // short title (Russian)
    const char *enBody;  // detailed help (English), nullptr = generic polarity text
    const char *ruBody;  // detailed help (Russian), nullptr = generic polarity text
};

const Entry kEntries[] = {
    {"BLB01", "Boot lock: write to boot from app forbidden",
     "Boot lock: запись в загрузочную область из приложения запрещена",
     "0 (programmed): SPM writes to the boot section from the application section are blocked. "
     "1 (unprogrammed): writes are allowed.",
     "0 (запрограммирован): запись (SPM) в загрузочную область из прикладной области запрещена. "
     "1 (не запрограммирован): запись разрешена."},
    {"BLB02", "Boot lock: read/exec boot from app forbidden",
     "Boot lock: чтение/выполнение загрузочной области из приложения запрещено",
     "0: reading/executing the boot section (LPM) from the application section is blocked. "
     "1: allowed.",
     "0: чтение/выполнение загрузочной области (LPM) из прикладной области запрещено. "
     "1: разрешено."},
    {"BLB11", "Boot lock: write to boot from boot forbidden",
     "Boot lock: запись в загрузочную область из неё самой запрещена",
     "0: SPM writes to the boot section from the boot section are blocked. "
     "1: allowed.",
     "0: запись (SPM) в загрузочную область из неё самой запрещена. "
     "1: разрешена."},
    {"BLB12", "Boot lock: read boot from boot forbidden",
     "Boot lock: чтение загрузочной области из неё самой запрещено",
     "0: LPM reads of the boot section from the boot section are blocked. "
     "1: allowed.",
     "0: чтение загрузочной области (LPM) из неё самой запрещено. "
     "1: разрешено."},
    {"BODEN", "Brown-out Detector enable (0 = on)",
     "Детектор пониженного питания включён (0)",
     "0: Brown-out Detector is enabled. 1: disabled.",
     "0: детектор пониженного питания включён. 1: выключен."},
    {"BODLEVEL", "Brown-out trigger level", "Порог детектора пониженного питания",
     "The BODLEVEL[2:0] combination selects the Brown-out threshold. "
     "For ATmega48/88/168/328: 111 = detector disabled, 110 = 1.8 V, 101 = 2.7 V, 100 = 4.3 V. "
     "ATmega8/16/8535 have a single BODLEVEL bit: 1 = 2.7 V, 0 = 4.0 V. "
     "ATtiny13 BODLEVEL[1:0]: 11 = disabled, 10 = 1.8 V, 01 = 2.7 V, 00 = 4.3 V.",
     "Комбинация BODLEVEL[2:0] задаёт порог детектора пониженного питания. "
     "Для ATmega48/88/168/328: 111 — детектор выключен, 110 — 1.8 В, 101 — 2.7 В, 100 — 4.3 В. "
     "У ATmega8/16/8535 один бит BODLEVEL: 1 — 2.7 В, 0 — 4.0 В. "
     "У ATtiny13 BODLEVEL[1:0]: 11 — выключен, 10 — 1.8 В, 01 — 2.7 В, 00 — 4.3 В."},
    {"BODLEVEL0", "Brown-out trigger level (bit 0)",
     "Порог детектора пониженного питания (бит 0)",
     "Bit 0 of the BODLEVEL[2:0] combination: for ATmega48/88/168/328 "
     "111 = detector disabled, 110 = 1.8 V, 101 = 2.7 V, 100 = 4.3 V. Other MCUs - see the datasheet.",
     "Бит 0 комбинации BODLEVEL[2:0]: для ATmega48/88/168/328 "
     "111 — детектор выключен, 110 — 1.8 В, 101 — 2.7 В, 100 — 4.3 В. У других МК — см. datasheet."},
    {"BODLEVEL1", "Brown-out trigger level (bit 1)",
     "Порог детектора пониженного питания (бит 1)",
     "Bit 1 of the BODLEVEL[2:0] combination: for ATmega48/88/168/328 "
     "111 = detector disabled, 110 = 1.8 V, 101 = 2.7 V, 100 = 4.3 V. Other MCUs - see the datasheet.",
     "Бит 1 комбинации BODLEVEL[2:0]: для ATmega48/88/168/328 "
     "111 — детектор выключен, 110 — 1.8 В, 101 — 2.7 В, 100 — 4.3 В. У других МК — см. datasheet."},
    {"BODLEVEL2", "Brown-out trigger level (bit 2)",
     "Порог детектора пониженного питания (бит 2)",
     "Bit 2 of the BODLEVEL[2:0] combination: for ATmega48/88/168/328 "
     "111 = detector disabled, 110 = 1.8 V, 101 = 2.7 V, 100 = 4.3 V. Other MCUs - see the datasheet.",
     "Бит 2 комбинации BODLEVEL[2:0]: для ATmega48/88/168/328 "
     "111 — детектор выключен, 110 — 1.8 В, 101 — 2.7 В, 100 — 4.3 В. У других МК — см. datasheet."},
    {"BOOTRST", "Boot reset vector", "Сброс по вектору загрузочной области",
     "0: after reset the MCU starts in the boot section. "
     "1: after reset the MCU starts at address 0x0000 of the application section.",
     "0: после сброса МК стартует с загрузочной области. "
     "1: после сброса МК стартует по адресу 0x0000 прикладной области."},
    {"BOOTSZ0", "Boot section size (bit 0)", "Размер загрузочной области (бит 0)",
     "Bit 0 of the BOOTSZ[1:0] combination: for ATmega328P "
     "11 = 256 words (512 B), 10 = 512 words, 01 = 1024 words, 00 = 2048 words. "
     "Depends on the Flash size - see the datasheet.",
     "Бит 0 комбинации BOOTSZ[1:0]: для ATmega328P "
     "11 — 256 слов (512 Б), 10 — 512 слов, 01 — 1024 слова, 00 — 2048 слов. "
     "Зависит от объёма Flash — см. datasheet."},
    {"BOOTSZ1", "Boot section size (bit 1)", "Размер загрузочной области (бит 1)",
     "Bit 1 of the BOOTSZ[1:0] combination: for ATmega328P "
     "11 = 256 words (512 B), 10 = 512 words, 01 = 1024 words, 00 = 2048 words. "
     "Depends on the Flash size - see the datasheet.",
     "Бит 1 комбинации BOOTSZ[1:0]: для ATmega328P "
     "11 — 256 слов (512 Б), 10 — 512 слов, 01 — 1024 слова, 00 — 2048 слов. "
     "Зависит от объёма Flash — см. datasheet."},
    {"CFD", "Clock Failure Detector", "Детектор отказа тактирования",
     "0: Clock Failure Detector enabled. 1: disabled (see the MCU datasheet).",
     "0: детектор отказа тактирования включён. 1: выключен (см. datasheet МК)."},
    {"CKDIV8", "System clock / 8 (0 = on)", "Делитель частоты на 8 (0 — включён)",
     "0: the system clock is divided by 8. 1: no division (full clock frequency). "
     "Note: factory default is divided by 8.",
     "0: системная частота делится на 8. 1: без деления (полная частота). "
     "Заводское значение — с делителем на 8."},
    {"CKOPT", "Oscillator full-swing mode", "Полный размах тактового генератора",
     "0: full-swing oscillator mode (rail-to-rail), needed for some crystals. "
     "1: reduced swing (lower power).",
     "0: полный размах тактового генератора (rail-to-rail), нужен для некоторых кварцев. "
     "1: уменьшенный размах (меньшее энергопотребление)."},
    {"CKOUT", "Clock output on CKOUT pin", "Вывод тактирования на пин CKOUT",
     "0: the system clock is output on the CKOUT pin. 1: the pin is a normal I/O.",
     "0: системная частота выводится на пин CKOUT. 1: пин работает как обычный I/O."},
    {"CKSEL", "Clock source select", "Выбор источника тактирования",
     "The CKSEL[3:0] combination selects the clock source: external crystal/resonator, "
     "external clock input, internal RC oscillator. "
     "Exact codes depend on the MCU model - see the datasheet (Clock Source Select table).",
     "Комбинация CKSEL[3:0] задаёт источник тактирования: внешний кварц/резонатор, "
     "внешний тактовый вход, внутренний RC-генератор. "
     "Точные коды зависят от модели МК — см. datasheet (таблица Clock Source Select)."},
    {"CKSEL0", "Clock source select (bit 0)", "Выбор источника тактирования (бит 0)",
     "Bit 0 of the CKSEL[3:0] combination (clock source select). "
     "Codes depend on the MCU model - see the datasheet.",
     "Бит 0 комбинации CKSEL[3:0] (выбор источника тактирования). "
     "Коды зависят от модели МК — см. datasheet."},
    {"CKSEL1", "Clock source select (bit 1)", "Выбор источника тактирования (бит 1)",
     "Bit 1 of the CKSEL[3:0] combination (clock source select). "
     "Codes depend on the MCU model - see the datasheet.",
     "Бит 1 комбинации CKSEL[3:0] (выбор источника тактирования). "
     "Коды зависят от модели МК — см. datasheet."},
    {"CKSEL2", "Clock source select (bit 2)", "Выбор источника тактирования (бит 2)",
     "Bit 2 of the CKSEL[3:0] combination (clock source select). "
     "Codes depend on the MCU model - see the datasheet.",
     "Бит 2 комбинации CKSEL[3:0] (выбор источника тактирования). "
     "Коды зависят от модели МК — см. datasheet."},
    {"CKSEL3", "Clock source select (bit 3)", "Выбор источника тактирования (бит 3)",
     "Bit 3 of the CKSEL[3:0] combination (clock source select). "
     "Codes depend on the MCU model - see the datasheet.",
     "Бит 3 комбинации CKSEL[3:0] (выбор источника тактирования). "
     "Коды зависят от модели МК — см. datasheet."},
    {"DWEN", "debugWIRE: 0 enables (ISP disabled)", "debugWIRE: 0 включает (ISP недоступно)",
     "0 (programmed): debugWIRE is enabled - RESET becomes the debugWIRE line and ISP "
     "programming is no longer available; restoring requires a high-voltage programmer. "
     "1 (unprogrammed): debugWIRE is disabled, normal ISP works.",
     "0 (запрограммирован): debugWIRE включён — вывод RESET становится линией debugWIRE, "
     "ISP-программирование невозможно; восстановление только высоковольтным программатором. "
     "1 (не запрограммирован): debugWIRE выключен, обычное ISP работает."},
    {"EESAVE", "Keep EEPROM on chip erase", "Сохранять EEPROM при стирании чипа",
     "0: the EEPROM is preserved during chip erase. "
     "1: the EEPROM is erased together with the Flash.",
     "0: EEPROM сохраняется при стирании кристалла (chip erase). "
     "1: EEPROM стирается вместе с Flash."},
    {"FSTRT", "Fast start-up", "Быстрый запуск после сброса",
     "0: fast start-up time. 1: normal start-up time (old MCUs).",
     "0: быстрое время запуска. 1: обычное время запуска (старые МК)."},
    {"HWBE", "Bootloader entry via HWB pin", "Вход в загрузчик по выводу HWB",
     "0: the bootloader can be entered by holding the HWB pin low at reset. "
     "1: HWB entry disabled.",
     "0: при сбросе с замкнутым на землю выводом HWB выполняется вход в загрузчик. "
     "1: вход по HWB отключён."},
    {"JTAGEN", "JTAG interface enable (0 = on)", "Включение JTAG-интерфейса (0 — включён)",
     "0: JTAG interface enabled (JTAG pins are not available as I/O). "
     "1: JTAG disabled, the pins work as normal I/O.",
     "0: JTAG-интерфейс включён (пины JTAG недоступны как I/O). "
     "1: JTAG выключен, пины работают как обычные I/O."},
    {"LB1", "Lock bit 1: memory protection (0 = on)", "Lock bit 1: защита памяти (0 — включена)",
     "Part of the lock combination LB2 LB1: 11 = no protection; "
     "10 = further programming of Flash/EEPROM is disabled (reading allowed); "
     "00 = programming and reading of Flash/EEPROM are disabled; 01 = not used. "
     "0 = bit programmed (protection on), 1 = unprogrammed.",
     "Входит в комбинацию LB2 LB1: 11 — защита отключена; "
     "10 — запрещено дальнейшее программирование Flash/EEPROM (чтение разрешено); "
     "00 — запрещены программирование и чтение Flash/EEPROM; 01 — не используется. "
     "0 — бит запрограммирован (защита включена), 1 — не запрограммирован."},
    {"LB2", "Lock bit 2: memory protection (0 = on)", "Lock bit 2: защита памяти (0 — включена)",
     "Part of the lock combination LB2 LB1: 11 = no protection; "
     "10 = further programming of Flash/EEPROM is disabled (reading allowed); "
     "00 = programming and reading of Flash/EEPROM are disabled; 01 = not used. "
     "0 = bit programmed (protection on), 1 = unprogrammed.",
     "Входит в комбинацию LB2 LB1: 11 — защита отключена; "
     "10 — запрещено дальнейшее программирование Flash/EEPROM (чтение разрешено); "
     "00 — запрещены программирование и чтение Flash/EEPROM; 01 — не используется. "
     "0 — бит запрограммирован (защита включена), 1 — не запрограммирован."},
    {"M103C", "ATmega103 compatibility mode", "Режим совместимости с ATmega103",
     "0: ATmega103 compatibility mode enabled. 1: normal mode.",
     "0: режим совместимости с ATmega103 включён. 1: обычный режим."},
    {"M161C", "ATmega161 compatibility mode", "Режим совместимости с ATmega161",
     "0: ATmega161 compatibility mode enabled. 1: normal mode.",
     "0: режим совместимости с ATmega161 включён. 1: обычный режим."},
    {"OCDEN", "On-Chip Debug enable (0 = on)", "Включение отладки OCD (0 — включена)",
     "0: On-Chip Debug enabled. 1: disabled.",
     "0: отладка On-Chip Debug включена. 1: выключена."},
    {"PLLCK", "Clock from PLL", "Тактирование от PLL",
     "0: clock from the PLL. 1: clock from the main oscillator (see the datasheet).",
     "0: тактирование от PLL. 1: тактирование от основного генератора (см. datasheet)."},
    {"PSC0RB", "PSC output RB, channel 0", "Выход PSC (RB), канал 0",
     "PSC output RB configuration, see the MCU datasheet.",
     "Конфигурация выхода PSC (RB), см. datasheet МК."},
    {"PSC1RB", "PSC output RB, channel 1", "Выход PSC (RB), канал 1",
     "PSC output RB configuration, see the MCU datasheet.",
     "Конфигурация выхода PSC (RB), см. datasheet МК."},
    {"PSC2RB", "PSC output RB, channel 2", "Выход PSC (RB), канал 2",
     "PSC output RB configuration, see the MCU datasheet.",
     "Конфигурация выхода PSC (RB), см. datasheet МК."},
    {"PSCRV", "PSC outputs reverse", "Инверсия выходов PSC",
     "0: PSC outputs are inverted. 1: normal polarity (see the datasheet).",
     "0: выходы PSC инвертированы. 1: обычная полярность (см. datasheet)."},
    {"RCEN", "RC oscillator enable (0 = on)", "Включение RC-генератора (0 — включён)",
     "0: internal RC oscillator enabled. 1: disabled.",
     "0: внутренний RC-генератор включён. 1: выключен."},
    {"RSTDISBL", "Disables RESET: only HV programmer restores",
     "Отключение вывода RESET: восстановление только HV-программатором",
     "0 (programmed): the RESET pin is disabled (works as normal I/O) and ISP "
     "programming is impossible - the MCU can only be restored with a high-voltage programmer. "
     "1 (unprogrammed): RESET works normally (normal reset and ISP programming).",
     "0 (запрограммирован): вывод RESET отключён (работает как обычный I/O), "
     "ISP-программирование невозможно — восстановить МК можно только высоковольтным программатором. "
     "1 (не запрограммирован): RESET работает штатно (обычный сброс и ISP-программирование)."},
    {"RSTDSBL", "Disables RESET: only HV programmer restores",
     "Отключение вывода RESET: восстановление только HV-программатором",
     "0 (programmed): the RESET pin is disabled (works as normal I/O) and ISP "
     "programming is impossible - the MCU can only be restored with a high-voltage programmer. "
     "1 (unprogrammed): RESET works normally.",
     "0 (запрограммирован): вывод RESET отключён (работает как обычный I/O), "
     "ISP-программирование невозможно — восстановить МК можно только высоковольтным программатором. "
     "1 (не запрограммирован): RESET работает штатно."},
    {"S8515C", "AT90S8515 compatibility mode", "Режим совместимости с AT90S8515",
     "0: AT90S8515 compatibility mode enabled. 1: normal mode.",
     "0: режим совместимости с AT90S8515 включён. 1: обычный режим."},
    {"S8535C", "AT90S8535 compatibility mode", "Режим совместимости с AT90S8535",
     "0: AT90S8535 compatibility mode enabled. 1: normal mode.",
     "0: режим совместимости с AT90S8535 включён. 1: обычный режим."},
    {"SELFPRGEN", "Self-programming enable (0 = on)", "Разрешение самопрограммирования (0 — разрешено)",
     "0: self-programming (SPM) allowed. 1: prohibited.",
     "0: самопрограммирование (SPM) разрешено. 1: запрещено."},
    {"SPIEN", "ISP enable: 1 disables serial programming",
     "ISP: 1 отключает последовательное программирование",
     "0 (programmed, factory default): serial programming (ISP) is enabled. "
     "1 (unprogrammed): ISP is disabled - the MCU cannot be programmed via USBasp/ISP anymore; "
     "restoring requires a high-voltage programmer.",
     "0 (запрограммирован, заводское значение): последовательное программирование (ISP) разрешено. "
     "1 (не запрограммирован): ISP отключено — МК перестаёт программироваться через USBasp/ISP; "
     "восстановление только высоковольтным программатором."},
    {"SUT", "Start-up time select", "Выбор времени запуска",
     "The SUT[1:0] combination together with CKSEL sets the start-up delay after "
     "reset/power-on; the values depend on the selected clock source (see the datasheet).",
     "Комбинация SUT[1:0] совместно с CKSEL задаёт задержку запуска после сброса/включения питания; "
     "значения зависят от выбранного источника тактирования (см. datasheet)."},
    {"SUT0", "Start-up time select (bit 0)", "Выбор времени запуска (бит 0)",
     "Bit 0 of the SUT[1:0] combination (start-up delay); depends on CKSEL - see the datasheet.",
     "Бит 0 комбинации SUT[1:0] (задержка запуска); зависит от CKSEL — см. datasheet."},
    {"SUT1", "Start-up time select (bit 1)", "Выбор времени запуска (бит 1)",
     "Bit 1 of the SUT[1:0] combination (start-up delay); depends on CKSEL - see the datasheet.",
     "Бит 1 комбинации SUT[1:0] (задержка запуска); зависит от CKSEL — см. datasheet."},
    {"TA0SEL", "Timer 0 clock source select", "Источник тактирования таймера 0",
     "Timer/Counter 0 clock source selection, see the MCU datasheet.",
     "Выбор источника тактирования Timer/Counter 0, см. datasheet МК."},
    {"WDTON", "Watchdog Timer always on (0 = on)", "Сторожевой таймер всегда включён (0 — включён)",
     "0 (programmed): the Watchdog Timer is always on and cannot be disabled by software. "
     "1 (unprogrammed): the watchdog is controlled by software (off by default).",
     "0 (запрограммирован): сторожевой таймер всегда включён и не отключается программно. "
     "1 (не запрограммирован): сторожевой таймер управляется программно (по умолчанию выключен)."},
};

bool useRussian(const QString &languageId)
{
    return languageId == QLatin1String("russian") || languageId == QLatin1String("ukraine");
}

const Entry *findEntry(const QString &bitName)
{
    for (const Entry &e : kEntries) {
        if (bitName == QLatin1String(e.name))
            return &e;
    }
    return nullptr;
}

QString genericBody(bool ru)
{
    if (ru)
        return QStringLiteral("0 (запрограммирован) — функция включена; "
                              "1 (не запрограммирован) — выключена. "
                              "Fuse-биты активны низким уровнем.");
    return QStringLiteral("0 (programmed) - function enabled; "
                          "1 (unprogrammed) - function disabled. "
                          "Fuse bits are active-low.");
}

QString wrapText(const QString &text, int maxChars)
{
    if (maxChars <= 0)
        return text;
    QStringList lines;
    const QStringList paragraphs = text.split(QLatin1Char('\n'));
    for (const QString &paragraph : paragraphs) {
        const QStringList words = paragraph.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        QString current;
        for (const QString &word : words) {
            if (current.isEmpty()) {
                current = word;
            } else if (current.size() + 1 + word.size() <= maxChars) {
                current += QLatin1Char(' ') + word;
            } else {
                lines << current;
                current = word;
            }
        }
        if (!current.isEmpty())
            lines << current;
    }
    return lines.join(QLatin1Char('\n'));
}

} // namespace

QString fuseBitDescription(const QString &bitName, const QString &languageId)
{
    const Entry *e = findEntry(bitName);
    if (!e)
        return {};
    const bool ru = useRussian(languageId);
    const QString title = QString::fromUtf8(ru ? e->ru : e->en);
    return QStringLiteral("%1 — %2").arg(bitName, title);
}

QString fuseBitHelp(const QString &bitName, const QString &languageId)
{
    const Entry *e = findEntry(bitName);
    if (!e)
        return {};
    const bool ru = useRussian(languageId);
    const QString title = fuseBitDescription(bitName, languageId);
    const char *rawBody = ru ? e->ruBody : e->enBody;
    const QString body = rawBody ? QString::fromUtf8(rawBody) : genericBody(ru);
    return title + QLatin1Char('\n') + body;
}

QString fuseBitTooltip(const QString &bitName, const QString &languageId, int maxChars)
{
    const QString help = fuseBitHelp(bitName, languageId);
    if (help.isEmpty())
        return {};
    return wrapText(help, maxChars);
}

} // namespace avrprogqt
