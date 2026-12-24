// AvrProgQT - tests for FusesList (port of FusesAndLocks.cs)
#include "core/FuseBitInfo.h"
#include "core/FuseSafety.h"
#include "core/Fuses.h"
#include "testutil.h"

#include <QtTest>

using namespace avrprogqt;

class TestFuses : public QObject
{
    Q_OBJECT

private:
    static QString bitsPath() { return testutil::dataDir() + QStringLiteral("/bits.xml"); }

private slots:
    void loadsBitsXml()
    {
        FusesList list;
        QString err;
        QVERIFY2(list.load(bitsPath(), &err), qPrintable(err));
        QVERIFY(list.contains(QStringLiteral("1e9381")));

        const FuseBitNames &bits = list.get(QStringLiteral("1e9381"));
        QCOMPARE(bits.lfd.size(), 8);
        QCOMPARE(bits.hfd.size(), 8);
        QCOMPARE(bits.efd.size(), 8);
        QCOMPARE(bits.lbd.size(), 8);
        QCOMPARE(bits.lfd.at(0), QStringLiteral("CKSEL0"));
        QCOMPARE(bits.hfd.at(0), QStringLiteral("BODLEVEL0"));
        QCOMPARE(bits.efd.at(0), QStringLiteral("BOOTRST"));
        QCOMPARE(bits.lbd.at(0), QStringLiteral("LB1"));
    }

    void unknownSignatureUsesDefaults()
    {
        FusesList list;
        QVERIFY(list.load(bitsPath()));
        QVERIFY(!list.contains(QStringLiteral("deadbeef")));
        const FuseBitNames &bits = list.get(QStringLiteral("deadbeef"));
        QCOMPARE(bits.lfd.size(), 8);
        for (int i = 0; i < 8; ++i)
            QCOMPARE(bits.lfd.at(i), QStringLiteral("?"));
        QCOMPARE(bits.lbd, bits.lfd);
    }

    void bitNameParsing()
    {
        const QStringList good = FusesList::getBitNames(QStringLiteral("A,B,C,D,,F,G,H"));
        QCOMPARE(good.size(), 8);
        QCOMPARE(good.at(0), QStringLiteral("A"));
        QCOMPARE(good.at(4), QString());
        QCOMPARE(good.at(7), QStringLiteral("H"));

        const QStringList shortList = FusesList::getBitNames(QStringLiteral("A,B"));
        QCOMPARE(shortList.size(), 8);
        QCOMPARE(shortList.at(0), QStringLiteral("?"));

        const QStringList empty = FusesList::getBitNames(QString());
        QCOMPARE(empty.size(), 8);
        QCOMPARE(empty.at(0), QStringLiteral("?"));

        const QStringList tooMany = FusesList::getBitNames(QStringLiteral("1,2,3,4,5,6,7,8,9"));
        QCOMPARE(tooMany.at(0), QStringLiteral("?"));
    }

    void criticalFuseSafetyChecks()
    {
        FusesList list;
        QVERIFY(list.load(bitsPath()));

        MCU t13(QStringLiteral("t13"), QStringLiteral("ATtiny13"), true, QStringLiteral("1e9007"), true,
                1024, 64, nullptr,
                {QStringLiteral("flash"), QStringLiteral("eeprom"), QStringLiteral("lfuse"),
                 QStringLiteral("hfuse"), QStringLiteral("lock")});
        // ATtiny13 (bits.xml): hfuse bit0 = RSTDISBL, bit3 = DWEN; lock bit0/1 = LB1/LB2
        QVERIFY(checkFuseSafety(list, t13, true, false, QStringLiteral("0x6A"), QStringLiteral("0xFE"),
                                QString(), QString())
                    .size() == 1);
        QCOMPARE(checkFuseSafety(list, t13, true, false, QStringLiteral("0x6A"), QStringLiteral("0xFE"),
                                 QString(), QString()).at(0).messageKey,
                 QStringLiteral("_CRIT_RSTDISBL"));
        QCOMPARE(checkFuseSafety(list, t13, true, false, QStringLiteral("0x6A"), QStringLiteral("0xF7"),
                                 QString(), QString()).at(0).messageKey,
                 QStringLiteral("_CRIT_DWEN"));
        // 0xFB: only bit2 is programmed (BODLEVEL1) -> not critical
        QVERIFY(checkFuseSafety(list, t13, true, false, QStringLiteral("0x6A"), QStringLiteral("0xFB"),
                                QString(), QString())
                    .isEmpty());
        // Lowercase / no 0x prefix accepted
        QCOMPARE(checkFuseSafety(list, t13, true, false, QStringLiteral("6a"), QStringLiteral("fe"),
                                 QString(), QString())
                     .at(0).messageKey,
                 QStringLiteral("_CRIT_RSTDISBL"));
        // Fuse checks disabled -> no issues
        QVERIFY(checkFuseSafety(list, t13, false, false, QStringLiteral("0x6A"), QStringLiteral("0xFE"),
                                QString(), QString())
                    .isEmpty());

        // Lock bits: LB1/LB2 programmed (bit0 or bit1 is 0) -> critical
        QCOMPARE(checkFuseSafety(list, t13, false, true, QString(), QString(), QString(),
                                 QStringLiteral("0xFE"))
                     .at(0).messageKey,
                 QStringLiteral("_CRIT_LOCK"));
        QCOMPARE(checkFuseSafety(list, t13, false, true, QString(), QString(), QString(),
                                 QStringLiteral("0xFD"))
                     .at(0).messageKey,
                 QStringLiteral("_CRIT_LOCK"));
        QVERIFY(checkFuseSafety(list, t13, false, true, QString(), QString(), QString(),
                                QStringLiteral("0xFF"))
                    .isEmpty());
        QVERIFY(checkFuseSafety(list, t13, true, true, QStringLiteral("0x6A"), QStringLiteral("0xFB"),
                                QString(), QStringLiteral("0xFF"))
                    .isEmpty());

        // ATmega328P: hfuse bit5 = SPIEN, bit6 = DWEN, bit7 = RSTDISBL
        MCU m328p(QStringLiteral("m328p"), QStringLiteral("ATmega328P"), true, QStringLiteral("1e950f"),
                  true, 32768, 1024, nullptr,
                  {QStringLiteral("lfuse"), QStringLiteral("hfuse"), QStringLiteral("efuse"),
                   QStringLiteral("lock")});
        // SPIEN is an active-low enable: 0 = ISP enabled (default), 1 = ISP disabled.
        QCOMPARE(checkFuseSafety(list, m328p, true, false, QStringLiteral("0xFF"),
                                 QStringLiteral("0xFF"), QStringLiteral("0xFD"), QString())
                     .at(0).messageKey,
                 QStringLiteral("_CRIT_SPIEN"));
        // 0x9F: DWEN=0 (bit6), SPIEN=0 (bit5, ISP enabled), RSTDISBL=1 -> DWEN only
        QCOMPARE(checkFuseSafety(list, m328p, true, false, QStringLiteral("0xFF"),
                                 QStringLiteral("0x9F"), QStringLiteral("0xFD"), QString())
                     .at(0).messageKey,
                 QStringLiteral("_CRIT_DWEN"));
        // 0x5F: RSTDISBL=0 (bit7), DWEN=1, SPIEN=0 -> RSTDISBL only
        QCOMPARE(checkFuseSafety(list, m328p, true, false, QStringLiteral("0xFF"),
                                 QStringLiteral("0x5F"), QStringLiteral("0xFD"), QString())
                     .at(0).messageKey,
                 QStringLiteral("_CRIT_RSTDISBL"));
        // 0xDF: SPIEN=0 (ISP enabled), DWEN=1, RSTDISBL=1 -> no critical bits
        QVERIFY(checkFuseSafety(list, m328p, true, false, QStringLiteral("0xFF"),
                                QStringLiteral("0xDF"), QStringLiteral("0xFD"), QString())
                    .isEmpty());

        // Unknown MCU signature -> no bit names, no warnings
        MCU unknown(QStringLiteral("x"), QStringLiteral("X"), true, QStringLiteral("deadbeef"), true, 0,
                    0, nullptr, {QStringLiteral("hfuse")});
        QVERIFY(checkFuseSafety(list, unknown, true, true, QStringLiteral("0x00"),
                                QStringLiteral("0x00"), QStringLiteral("0x00"), QStringLiteral("0x00"))
                    .isEmpty());
    }

    void fuseBitDescriptions()
    {
        const QString ru = fuseBitDescription(QStringLiteral("RSTDISBL"), QStringLiteral("russian"));
        const QString en = fuseBitDescription(QStringLiteral("RSTDISBL"), QStringLiteral("english"));
        QVERIFY(ru.startsWith(QStringLiteral("RSTDISBL — ")));
        QVERIFY(en.startsWith(QStringLiteral("RSTDISBL — ")));
        QVERIFY(ru.contains(QStringLiteral("RESET")));
        QVERIFY(en.contains(QStringLiteral("RESET")));
        QVERIFY(ru != en);
        // ukraine uses the Russian descriptions as well
        QCOMPARE(fuseBitDescription(QStringLiteral("SPIEN"), QStringLiteral("ukraine")),
                 fuseBitDescription(QStringLiteral("SPIEN"), QStringLiteral("russian")));
        QVERIFY(fuseBitDescription(QStringLiteral("CKSEL0"), QStringLiteral("english")).contains(
            QStringLiteral("Clock")));
        QVERIFY(fuseBitDescription(QStringLiteral("LB1"), QStringLiteral("russian")).contains(
            QStringLiteral("Lock")));
        QVERIFY(fuseBitDescription(QStringLiteral("WDTON"), QStringLiteral("english")).contains(
            QStringLiteral("Watchdog")));
        // Russian text must be proper UTF-8, not Latin-1 mojibake.
        QVERIFY(ru.contains(QString::fromUtf8("Отключение")));
        QVERIFY(ru.contains(QString::fromUtf8("RESET")));
        QVERIFY(!ru.contains(QString::fromUtf8("Ð")));
        QVERIFY(!ru.contains(QChar(0xFFFD)));

        // Detailed help: explicit 0/1 meaning and combination tables.
        const QString rstHelp = fuseBitHelp(QStringLiteral("RSTDISBL"), QStringLiteral("russian"));
        QVERIFY(rstHelp.contains(QStringLiteral("0 (запрограммирован)")));
        QVERIFY(rstHelp.contains(QStringLiteral("1 (не запрограммирован)")));
        QVERIFY(rstHelp.contains(QStringLiteral("высоковольтным программатором")));
        QVERIFY(rstHelp.contains(QLatin1Char('\n')));

        const QString bodHelp = fuseBitHelp(QStringLiteral("BODLEVEL0"), QStringLiteral("russian"));
        QVERIFY2(bodHelp.contains(QStringLiteral("4.3")), qPrintable(bodHelp));
        QVERIFY2(bodHelp.contains(QStringLiteral("2.7")), qPrintable(bodHelp));
        QVERIFY2(bodHelp.contains(QStringLiteral("1.8")), qPrintable(bodHelp));
        QVERIFY2(bodHelp.contains(QStringLiteral("BODLEVEL[2:0]")), qPrintable(bodHelp));
        const QString bodEn = fuseBitHelp(QStringLiteral("BODLEVEL2"), QStringLiteral("english"));
        QVERIFY(bodEn.contains(QStringLiteral("4.3 V")));
        QVERIFY(bodEn.contains(QStringLiteral("111")));

        const QString lbHelp = fuseBitHelp(QStringLiteral("LB1"), QStringLiteral("english"));
        QVERIFY(lbHelp.contains(QStringLiteral("LB2 LB1")));
        QVERIFY(lbHelp.contains(QStringLiteral("11")));
        QVERIFY(lbHelp.contains(QStringLiteral("10")));
        QVERIFY(lbHelp.contains(QStringLiteral("00")));

        // SPIEN: 0 = ISP enabled, 1 = ISP disabled (not the other way round).
        const QString spienRu = fuseBitHelp(QStringLiteral("SPIEN"), QStringLiteral("russian"));
        QVERIFY2(spienRu.contains(QStringLiteral("0 (запрограммирован, заводское значение): "
                                                 "последовательное программирование (ISP) разрешено")),
                 qPrintable(spienRu));
        QVERIFY2(spienRu.contains(QStringLiteral("1 (не запрограммирован): ISP отключено")),
                 qPrintable(spienRu));

        const QString ckselHelp = fuseBitHelp(QStringLiteral("CKSEL1"), QStringLiteral("russian"));
        QVERIFY(ckselHelp.contains(QStringLiteral("CKSEL[3:0]")));
        QVERIFY(ckselHelp.contains(QStringLiteral("тактирования")));
        // Unknown bit -> empty help
        QVERIFY(fuseBitHelp(QStringLiteral("NO_SUCH_BIT"), QStringLiteral("english")).isEmpty());

        // Tooltip is word-wrapped into short lines (maxChars).
        const QString tip = fuseBitTooltip(QStringLiteral("BLB01"), QStringLiteral("russian"), 40);
        QVERIFY(tip.contains(QLatin1Char('\n')));
        for (const QString &line : tip.split(QLatin1Char('\n')))
            QVERIFY2(line.size() <= 40, qPrintable(line));
        QVERIFY(tip.startsWith(QStringLiteral("BLB01")));
        // Short description stays single-line; tooltip wraps the detailed help.
        const QString cfdDesc = fuseBitDescription(QStringLiteral("CFD"), QStringLiteral("english"));
        QVERIFY(!cfdDesc.contains(QLatin1Char('\n')));
        const QString cfdTip = fuseBitTooltip(QStringLiteral("CFD"), QStringLiteral("english"), 56);
        QVERIFY(cfdTip.startsWith(QStringLiteral("CFD")));
        for (const QString &line : cfdTip.split(QLatin1Char('\n')))
            QVERIFY2(line.size() <= 56, qPrintable(line));

        // Unknown / empty names have no description
        QVERIFY(fuseBitDescription(QStringLiteral("NO_SUCH_BIT"), QStringLiteral("english")).isEmpty());
        QVERIFY(fuseBitDescription(QString(), QStringLiteral("english")).isEmpty());
        QVERIFY(fuseBitTooltip(QStringLiteral("NO_SUCH_BIT"), QStringLiteral("english")).isEmpty());
    }

    void missingFileFails()
    {
        FusesList list;
        QString err;
        QVERIFY(!list.load(QStringLiteral("/nonexistent/bits.xml"), &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(!list.contains(QStringLiteral("1e9381")));
    }

    void corruptFileFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("bits.xml"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("<fuseBits><mcu signature=\"x\">");
        f.close();

        FusesList list;
        QString err;
        QVERIFY(!list.load(path, &err));
        QVERIFY(!err.isEmpty());
    }
};

QTEST_MAIN(TestFuses)
#include "test_fuses.moc"
