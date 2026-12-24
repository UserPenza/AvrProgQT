// AvrProgQT - tests for the avrdude.conf parser (port of Avrdude.cs)
#include "core/AvrdudeConf.h"
#include "testutil.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace avrprogqt;

class TestConf : public QObject
{
    Q_OBJECT

private:
    static QString confPath() { return testutil::testsDir() + QStringLiteral("/data/avrdude.conf"); }

private slots:
    void initTestCase() { QVERIFY(testutil::loadEnglish()); }

    void parsesRealConfigCounts()
    {
        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(confPath(), lc.log);

        QCOMPARE(conf.activeProgrammers(), 184);
        QCOMPARE(conf.activeMcus(), 392);
        QVERIFY2(lc.contains(QStringLiteral("Loaded 184 programmers and 392 MCUs")),
                 qPrintable(lc.all()));
    }

    void findsKnownParts()
    {
        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(confPath(), lc.log);

        const MCU *m328p = nullptr;
        const MCU *t13 = nullptr;
        const Programmer *usbasp = nullptr;
        for (const auto &m : conf.mcus()) {
            if (m->id == QLatin1String("m328p"))
                m328p = m.get();
            if (m->id == QLatin1String("t13"))
                t13 = m.get();
        }
        for (const auto &p : conf.programmers()) {
            if (p->id == QLatin1String("usbasp"))
                usbasp = p.get();
        }

        QVERIFY(m328p);
        QCOMPARE(m328p->signature(), QStringLiteral("1e950f"));
        QCOMPARE(m328p->flash(), 32768);
        QCOMPARE(m328p->eeprom(), 1024);
        QCOMPARE(m328p->desc(), QStringLiteral("ATmega328P"));
        QVERIFY(m328p->memoryTypes().contains(QStringLiteral("flash")));
        QVERIFY(m328p->memoryTypes().contains(QStringLiteral("eeprom")));
        QVERIFY(m328p->memoryTypes().contains(QStringLiteral("lfuse")));
        QVERIFY(m328p->memoryTypes().contains(QStringLiteral("hfuse")));
        QVERIFY(m328p->memoryTypes().contains(QStringLiteral("efuse")));
        QVERIFY(m328p->memoryTypes().contains(QStringLiteral("lock")));
        QVERIFY(!m328p->ignore);

        QVERIFY(t13);
        QCOMPARE(t13->signature(), QStringLiteral("1e9007"));
        QCOMPARE(t13->flash(), 1024);
        QCOMPARE(t13->eeprom(), 64);
        QCOMPARE(t13->desc(), QStringLiteral("ATtiny13"));

        QVERIFY(usbasp);
        QVERIFY(usbasp->desc().contains(QStringLiteral("USBasp"), Qt::CaseInsensitive));
    }

    void splitsMultipleIds()
    {
        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(confPath(), lc.log);

        bool hasAvrftdi = false;
        bool has2232h = false;
        for (const auto &p : conf.programmers()) {
            if (p->id == QLatin1String("avrftdi"))
                hasAvrftdi = true;
            if (p->id == QLatin1String("2232h"))
                has2232h = true;
        }
        QVERIFY(hasAvrftdi);
        QVERIFY(has2232h);

        QCOMPARE(AvrdudeConf::splitIds(QStringLiteral("a\" , \"b")), QStringList({QStringLiteral("a"), QStringLiteral("b")}));
        QCOMPARE(AvrdudeConf::splitIds(QStringLiteral("only")), QStringList({QStringLiteral("only")}));
    }

    void helperFunctions()
    {
        QCOMPARE(AvrdudeConf::formatMcuDesc(QStringLiteral("atmega328p")), QStringLiteral("ATmega328P"));
        QCOMPARE(AvrdudeConf::formatMcuDesc(QStringLiteral("attiny13")), QStringLiteral("ATtiny13"));
        QCOMPARE(AvrdudeConf::formatMcuDesc(QStringLiteral("atxmega32a4")), QStringLiteral("ATxmega32A4"));
        QCOMPARE(AvrdudeConf::parseSignature(QStringLiteral("0x1E 0x93 0x07")), QStringLiteral("1E9307"));
    }

    void missingConfigLogsError()
    {
        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(QStringLiteral("/nonexistent/path/avrdude.conf"), lc.log);
        QCOMPARE(conf.activeProgrammers(), 0);
        QCOMPARE(conf.activeMcus(), 0);
        QVERIFY2(lc.contains(QStringLiteral("is missing")), qPrintable(lc.all()));
    }

    void tooLargeConfigIsRejected()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("big.conf"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        QVERIFY(f.resize(11 * 1024 * 1024));
        f.close();

        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(path, lc.log);
        QVERIFY2(lc.contains(QStringLiteral("is too large")), qPrintable(lc.all()));
        QCOMPARE(conf.activeMcus(), 0);
    }

    void emptyConfigReportsNothingFound()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("empty.conf"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("# nothing here\n");
        f.close();

        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(path, lc.log);
        QVERIFY2(lc.contains(QStringLiteral("Nothing was found")), qPrintable(lc.all()));
    }

    void parentInheritance()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("mini.conf"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"(
part
    id = "base";
    desc = "atmega base";
    signature = 0x1E 0x90 0x07;
    memory "flash"
        size = 0x400;
    ;
    memory "eeprom"
        size = 64;
    ;
    memory "lfuse"
        size = 1;
    ;
;
part parent "base"
    id = "derived";
    desc = "derived part";
;
programmer
    id = "prog1";
    desc = "Test programmer";
;
)");
        f.close();

        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(path, lc.log);
        QCOMPARE(conf.activeProgrammers(), 1);
        QCOMPARE(conf.activeMcus(), 2);

        const MCU *base = nullptr;
        const MCU *derived = nullptr;
        for (const auto &m : conf.mcus()) {
            if (m->id == QLatin1String("base"))
                base = m.get();
            if (m->id == QLatin1String("derived"))
                derived = m.get();
        }
        QVERIFY(base);
        QVERIFY(derived);
        QCOMPARE(base->flash(), 1024);
        QCOMPARE(base->eeprom(), 64);
        QCOMPARE(derived->flash(), 1024);
        QCOMPARE(derived->eeprom(), 64);
        QCOMPARE(derived->signature(), QStringLiteral("1e9007"));
        QCOMPARE(derived->desc(), QStringLiteral("DERIVED PART"));
        QVERIFY(derived->memoryTypes().contains(QStringLiteral("flash")));
        QVERIFY(derived->memoryTypes().contains(QStringLiteral("lfuse")));
        QVERIFY(derived->memoryTypes().contains(QStringLiteral("eeprom")));
    }

    void ignoreAndHideRules()
    {
        Part deprecated(QStringLiteral("x"), QStringLiteral("Deprecated thing"), true, nullptr);
        QVERIFY(deprecated.ignore);
        Part dot(QStringLiteral(".hidden"), QStringLiteral("Visible"), true, nullptr);
        QVERIFY(dot.ignore);

        Part noDesc(QStringLiteral("y"), QString(), false, nullptr);
        QVERIFY(!noDesc.ignore);
        QCOMPARE(noDesc.desc(), QStringLiteral("?"));

        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(confPath(), lc.log);
        const MCU *m328p = nullptr;
        for (const auto &m : conf.mcus()) {
            if (m->id == QLatin1String("m328p")) {
                m328p = m.get();
                break;
            }
        }
        QVERIFY(m328p);
        QVERIFY(!m328p->hide({}));
        QVERIFY(m328p->hide({QStringLiteral("m328p")}));
    }
};

QTEST_MAIN(TestConf)
#include "test_conf.moc"
