// AvrProgQT - tests for FuseDecoder (decoded fuse/lock settings)
#include "core/FuseDecoder.h"
#include "testutil.h"

#include <QtTest>

using namespace avrprogqt;

namespace {

MCU makeMcu(const QString &id, const QString &desc, const QString &sig, int flash, int eeprom)
{
    return MCU(id, desc, true, sig, true, flash, eeprom, nullptr,
               {QStringLiteral("flash"), QStringLiteral("eeprom"), QStringLiteral("lfuse"),
                QStringLiteral("hfuse"), QStringLiteral("lock")});
}

QString decode(const MCU &mcu, const QString &lf, const QString &hf, const QString &ef,
               const QString &lock, const QString &lang = QStringLiteral("russian"))
{
    return decodeFuseSettings(mcu, lf, hf, ef, lock, lang);
}

} // namespace

class TestFuseDecode : public QObject
{
    Q_OBJECT

private slots:
    void attiny13Defaults()
    {
        const MCU mcu = makeMcu(QStringLiteral("t13"), QStringLiteral("ATtiny13"),
                                QStringLiteral("1e9007"), 1024, 64);
        const QString text = decode(mcu, QStringLiteral("0x6A"), QStringLiteral("0xFB"), QString(),
                                    QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("ATtiny13 (t13)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("1E 90 07")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("LFUSE=0x6A")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("HFUSE=0xFB")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("LOCK=0xFF")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Внутренний RC-генератор 9.6 МГц")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("CKSEL=10")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("1.2 MHz")), qPrintable(text)); // 9.6 MHz / 8
        QVERIFY2(text.contains(QStringLiteral("Делитель частоты на 8 (CKDIV8): включён")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Время запуска (SUT): 14 CK + 64 мс")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Сторожевой таймер (WDTON): управляется программно")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("EEPROM (EESAVE): стирается вместе с Flash")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("ISP-программирование (SPIEN): разрешено")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Сброс RESET (RSTDISBL): работает штатно")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("debugWIRE (DWEN): выключен")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Самопрограммирование (SELFPRGEN): запрещено")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Порог Brown-out (BODLEVEL): 2.7 В (01)")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("защита отключена (LB2 LB1 = 11)")), qPrintable(text));
    }

    void attiny13DangerousBits()
    {
        const MCU mcu = makeMcu(QStringLiteral("t13"), QStringLiteral("ATtiny13"),
                                QStringLiteral("1e9007"), 1024, 64);
        // lfuse 0xEA: SPIEN=1 (disabled); hfuse 0xFE: RSTDISBL=0 (RESET disabled)
        const QString text = decode(mcu, QStringLiteral("0xEA"), QStringLiteral("0xFE"), QString(),
                                    QStringLiteral("0xFE"));
        QVERIFY2(text.contains(QStringLiteral("ISP-программирование (SPIEN): ОТКЛЮЧЕНО")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Сброс RESET (RSTDISBL): ОТКЛЮЧЁН")), qPrintable(text));
        // BODLEVEL = 11 (bits 2..1 = 11 -> 0xFE: bits1,2=1) -> disabled
        QVERIFY2(text.contains(QStringLiteral("Порог Brown-out (BODLEVEL): выключен (11)")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("LB2 LB1 = 10")), qPrintable(text));
    }

    void atmega8Defaults()
    {
        const MCU mcu = makeMcu(QStringLiteral("m8"), QStringLiteral("ATmega8"),
                                QStringLiteral("1e9307"), 8192, 512);
        const QString text = decode(mcu, QStringLiteral("0xE1"), QStringLiteral("0xD9"), QString(),
                                    QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("ATmega8 (m8)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Внутренний RC-генератор 1.0 МГц (CKSEL=0001)")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Время запуска (SUT): + 65 мс")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Детектор Brown-out (BODEN): выключен")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Порог Brown-out (BODLEVEL): 2.7 В (BODLEVEL=1)")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Сторожевой таймер (WDTON): управляется программно")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("EEPROM (EESAVE): стирается вместе с Flash")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("ISP-программирование (SPIEN): разрешено")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Сброс RESET (RSTDISBL): работает штатно")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Размер загрузочной области (BOOTSZ): 1024 слов")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Вектор сброса (BOOTRST): начало прикладной области")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("защита отключена (LB2 LB1 = 11)")), qPrintable(text));

        // BOD enabled (BODEN=0) + 4.0V (BODLEVEL=0): lfuse 0x21
        const QString bod = decode(mcu, QStringLiteral("0x21"), QStringLiteral("0xD9"), QString(),
                                   QStringLiteral("0xFF"));
        QVERIFY2(bod.contains(QStringLiteral("Детектор Brown-out (BODEN): включён — 4.0 В")),
                 qPrintable(bod));
    }

    void atmega16Default()
    {
        const MCU mcu = makeMcu(QStringLiteral("m16"), QStringLiteral("ATmega16"),
                                QStringLiteral("1e9403"), 16384, 512);
        const QString text = decode(mcu, QStringLiteral("0xE1"), QStringLiteral("0x99"), QString(),
                                    QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("ATmega16 (m16)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Внутренний RC-генератор 1.0 МГц")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Отладка On-Chip Debug (OCDEN): выключена")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("JTAG-интерфейс (JTAGEN): включён")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("ISP-программирование (SPIEN): разрешено")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("1024 слов")), qPrintable(text));

        // JTAGEN=1 (disabled): hfuse 0xD9
        const QString noJtag = decode(mcu, QStringLiteral("0xE1"), QStringLiteral("0xD9"), QString(),
                                      QStringLiteral("0xFF"));
        QVERIFY2(noJtag.contains(QStringLiteral("JTAG-интерфейс (JTAGEN): выключен")),
                 qPrintable(noJtag));
    }

    void atmega8535Default()
    {
        const MCU mcu = makeMcu(QStringLiteral("m8535"), QStringLiteral("ATmega8535"),
                                QStringLiteral("1e9308"), 8192, 512);
        const QString text = decode(mcu, QStringLiteral("0xE1"), QStringLiteral("0x99"), QString(),
                                    QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("ATmega8535 (m8535)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Внутренний RC-генератор 1.0 МГц")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Совместимость с AT90S8535 (S8535C): выключена")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Сторожевой таймер (WDTON): всегда включён")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("1024 слов")), qPrintable(text));
    }

    void atmega88Defaults()
    {
        const MCU mcu = makeMcu(QStringLiteral("m88"), QStringLiteral("ATmega88"),
                                QStringLiteral("1e930a"), 8192, 512);
        const QString text = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xDF"),
                                    QStringLiteral("0xF9"), QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("ATmega88 (m88)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Внутренний RC-генератор 8.0 МГц (CKSEL=0010)")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("1.0 МГц")), qPrintable(text)); // 8 MHz / 8
        QVERIFY2(text.contains(QStringLiteral("Делитель частоты на 8 (CKDIV8): включён")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Вывод тактирования (CKOUT): выключен")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("14 CK + 64 мс")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Порог Brown-out (BODLEVEL): детектор выключен (111)")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("ISP-программирование (SPIEN): разрешено")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("debugWIRE (DWEN): выключен")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Сброс RESET (RSTDISBL): работает штатно")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("1024 слов")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Вектор сброса (BOOTRST): начало прикладной области")),
                 qPrintable(text));
    }

    void atmega48HasNoBootSection()
    {
        const MCU mcu = makeMcu(QStringLiteral("m48"), QStringLiteral("ATmega48"),
                                QStringLiteral("1e9205"), 4096, 256);
        const QString text = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xDF"),
                                    QStringLiteral("0xFF"), QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("ATmega48 (m48)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Самопрограммирование (SELFPRGEN): запрещено")),
                 qPrintable(text));
        QVERIFY2(!text.contains(QStringLiteral("BOOTSZ")), qPrintable(text));
        QVERIFY2(!text.contains(QStringLiteral("BOOTRST")), qPrintable(text));
    }

    void atmega328pDefaultsAndBodLevels()
    {
        const MCU mcu = makeMcu(QStringLiteral("m328p"), QStringLiteral("ATmega328P"),
                                QStringLiteral("1e950f"), 32768, 1024);
        const QString text = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"),
                                    QStringLiteral("0xFD"), QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("ATmega328P (m328p)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("1E 95 0F")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Внутренний RC-генератор 8.0 МГц")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("1.0 МГц")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Порог Brown-out (BODLEVEL): 2.7 В (101)")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("ISP-программирование (SPIEN): разрешено")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("2048 слов")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Вектор сброса (BOOTRST): начало прикладной области")),
                 qPrintable(text));

        auto bod = [&mcu](const QString &ef) {
            return decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"), ef,
                          QStringLiteral("0xFF"));
        };
        QVERIFY2(bod(QStringLiteral("0xFC")).contains(QStringLiteral("4.3 В (100)")),
                 qPrintable(bod(QStringLiteral("0xFC"))));
        QVERIFY2(bod(QStringLiteral("0xFE")).contains(QStringLiteral("1.8 В (110)")),
                 qPrintable(bod(QStringLiteral("0xFE"))));
        QVERIFY2(bod(QStringLiteral("0xFF")).contains(QStringLiteral("детектор выключен (111)")),
                 qPrintable(bod(QStringLiteral("0xFF"))));
    }

    void lockModes()
    {
        const MCU mcu = makeMcu(QStringLiteral("m328p"), QStringLiteral("ATmega328P"),
                                QStringLiteral("1e950f"), 32768, 1024);
        const QString none = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"),
                                    QStringLiteral("0xFD"), QStringLiteral("0xFF"));
        QVERIFY(none.contains(QStringLiteral("защита отключена (LB2 LB1 = 11)")));

        const QString mode2 = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"),
                                     QStringLiteral("0xFD"), QStringLiteral("0xFE"));
        QVERIFY2(mode2.contains(QStringLiteral("LB2 LB1 = 10")), qPrintable(mode2));
        QVERIFY2(mode2.contains(QStringLiteral("дальнейшее программирование Flash/EEPROM запрещено")),
                 qPrintable(mode2));

        const QString mode3 = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"),
                                     QStringLiteral("0xFD"), QStringLiteral("0xFC"));
        QVERIFY2(mode3.contains(QStringLiteral("LB2 LB1 = 00")), qPrintable(mode3));
        QVERIFY2(mode3.contains(QStringLiteral("программирование и проверка Flash/EEPROM запрещены")),
                 qPrintable(mode3));

        // BLB01/BLB02: 0xFB = 1111 1011 -> BLB01=0, BLB02=1 -> BLB0 mode 10
        const QString blb0 = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"),
                                    QStringLiteral("0xFD"), QStringLiteral("0xFB"));
        QVERIFY2(blb0.contains(QStringLiteral("Защита загрузчика 0 (BLB02 BLB01): "
                                              "SPM не может писать в прикладную область")),
                 qPrintable(blb0));
        // 0xE7 = 1110 0111 -> BLB12=1 BLB11=0 (mode 10), BLB02=0 BLB01=1 (mode 01)
        const QString blb1 = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"),
                                    QStringLiteral("0xFD"), QStringLiteral("0xE7"));
        QVERIFY2(blb1.contains(QStringLiteral("Защита загрузчика 1 (BLB12 BLB11): "
                                              "SPM не может писать в загрузочную область")),
                 qPrintable(blb1));
        QVERIFY2(blb1.contains(QStringLiteral("Защита загрузчика 0 (BLB02 BLB01): "
                                              "LPM из загрузчика не может читать прикладную область")),
                 qPrintable(blb1));
    }

    void englishLanguage()
    {
        const MCU mcu = makeMcu(QStringLiteral("m328p"), QStringLiteral("ATmega328P"),
                                QStringLiteral("1e950f"), 32768, 1024);
        const QString text = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"),
                                    QStringLiteral("0xFD"), QStringLiteral("0xFF"),
                                    QStringLiteral("english"));
        QVERIFY2(text.contains(QStringLiteral("Controller: ATmega328P (m328p)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Internal RC oscillator 8.0 MHz")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("divided by 8: 1.0 MHz")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Brown-out level (BODLEVEL): 2.7 V (101)")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Memory protection (Lock): no protection")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Boot section size (BOOTSZ): 2048 words")),
                 qPrintable(text));
    }

    void unknownMcuFallback()
    {
        const MCU mcu = makeMcu(QStringLiteral("custom"), QStringLiteral("Custom MCU"),
                                QStringLiteral("deadbeef"), 4096, 256);
        const QString text = decode(mcu, QStringLiteral("0x62"), QStringLiteral("0xD9"), QString(),
                                    QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("Custom MCU (custom)")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Подробная расшифровка")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("LFUSE = 0x62")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("HFUSE = 0xD9")), qPrintable(text));
    }

    void memoryUsage()
    {
        const MCU mcu = makeMcu(QStringLiteral("t13"), QStringLiteral("ATtiny13"),
                                QStringLiteral("1e9007"), 1024, 64);
        // No files selected
        QString text = decode(mcu, QStringLiteral("0x6A"), QStringLiteral("0xFB"), QString(),
                              QStringLiteral("0xFF"));
        QVERIFY2(text.contains(QStringLiteral("Занято памяти (выбранные файлы):")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Flash: файл не выбран")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("EEPROM: файл не выбран")), qPrintable(text));

        // Flash file measured (716 bytes of 1024), EEPROM not selected
        FuseMemoryUsage flash;
        flash.used = 716;
        flash.file = QStringLiteral("/tmp/fw/attiny13_flash.hex");
        text = decodeFuseSettings(mcu, QStringLiteral("0x6A"), QStringLiteral("0xFB"), QString(),
                                  QStringLiteral("0xFF"), QStringLiteral("russian"), flash,
                                  FuseMemoryUsage());
        QVERIFY2(text.contains(QStringLiteral("Flash: 716 / 1024 B (69.92%) — attiny13_flash.hex")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("EEPROM: файл не выбран")), qPrintable(text));
        QVERIFY2(!text.contains(QStringLiteral("[!]")), qPrintable(text));

        // Overflowing EEPROM file (716 > 64) marked with [!]
        FuseMemoryUsage eeprom;
        eeprom.used = 716;
        eeprom.file = QStringLiteral("/tmp/e.bin");
        text = decodeFuseSettings(mcu, QStringLiteral("0x6A"), QStringLiteral("0xFB"), QString(),
                                  QStringLiteral("0xFF"), QStringLiteral("russian"), FuseMemoryUsage(),
                                  eeprom);
        QVERIFY2(text.contains(QStringLiteral("EEPROM: 716 / 64 B (1118.75%) [!] превышает объём МК — e.bin")),
                 qPrintable(text));

        // File selected but size unknown
        FuseMemoryUsage missing;
        missing.file = QStringLiteral("/tmp/missing.hex");
        text = decodeFuseSettings(mcu, QStringLiteral("0x6A"), QStringLiteral("0xFB"), QString(),
                                  QStringLiteral("0xFF"), QStringLiteral("russian"), missing,
                                  FuseMemoryUsage());
        QVERIFY2(text.contains(QStringLiteral("Flash: размер не определён (файл не найден?)")),
                 qPrintable(text));

        // English localization
        text = decodeFuseSettings(mcu, QStringLiteral("0x6A"), QStringLiteral("0xFB"), QString(),
                                  QStringLiteral("0xFF"), QStringLiteral("english"), flash,
                                  FuseMemoryUsage());
        QVERIFY2(text.contains(QStringLiteral("Memory usage (selected files):")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Flash: 716 / 1024 B (69.92%) — attiny13_flash.hex")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("EEPROM: no file selected")), qPrintable(text));
    }

    void emptyValues()
    {
        const MCU mcu = makeMcu(QStringLiteral("t13"), QStringLiteral("ATtiny13"),
                                QStringLiteral("1e9007"), 1024, 64);
        const QString text = decode(mcu, QString(), QString(), QString(), QString());
        QVERIFY2(text.contains(QStringLiteral("ATtiny13")), qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("Нет значений fuse")), qPrintable(text));
    }
};

QTEST_MAIN(TestFuseDecode)
#include "test_fusedecode.moc"
