// AvrProgQT - tests for the command line generator (port of CmdLine.cs)
#include "core/CmdLine.h"
#include "testutil.h"

#include <QtTest>

using namespace avrprogqt;

class TestCmdLine : public QObject
{
    Q_OBJECT

private:
    static CmdLineState baseState()
    {
        CmdLineState s;
        s.programmerId = QStringLiteral("usbasp");
        s.hasProgrammer = true;
        s.mcuId = QStringLiteral("t13");
        s.hasMcu = true;
        s.mcuMemoryTypes = {QStringLiteral("flash"), QStringLiteral("eeprom"),
                            QStringLiteral("lfuse"), QStringLiteral("hfuse"),
                            QStringLiteral("efuse"), QStringLiteral("lock")};
        s.flashFileOperation = QStringLiteral("w");
        s.flashFileFormat = QStringLiteral("a");
        s.eepromFileOperation = QStringLiteral("w");
        s.eepromFileFormat = QStringLiteral("a");
        return s;
    }

private slots:
    void minimalFlashWrite()
    {
        CmdLineState s = baseState();
        s.bitClock = QStringLiteral("2.66");
        s.verbosity = 1;
        s.flashFile = QStringLiteral("/tmp/a.hex");
        const auto g = CmdLine::generate(s);
        QCOMPARE(g.display, QStringLiteral("-c usbasp -p t13 -B 2.66 -v -U flash:w:\"/tmp/a.hex\":i "));
        QCOMPARE(g.args, QStringList({QStringLiteral("-c"), QStringLiteral("usbasp"),
                                      QStringLiteral("-p"), QStringLiteral("t13"),
                                      QStringLiteral("-B"), QStringLiteral("2.66"),
                                      QStringLiteral("-v"), QStringLiteral("-U"),
                                      QStringLiteral("flash:w:/tmp/a.hex:i")}));
    }

    void readWithAutoFormatBecomesIntelHex()
    {
        CmdLineState s = baseState();
        s.flashFile = QStringLiteral("/tmp/read.hex");
        s.flashFileOperation = QStringLiteral("r");
        s.flashFileFormat = QStringLiteral("a");
        const auto g = CmdLine::generateFlash(s);
        QCOMPARE(g.display, QStringLiteral("-c usbasp -p t13 -U flash:r:\"/tmp/read.hex\":i "));
        QCOMPARE(g.args, QStringList({QStringLiteral("-c"), QStringLiteral("usbasp"),
                                      QStringLiteral("-p"), QStringLiteral("t13"),
                                      QStringLiteral("-U"), QStringLiteral("flash:r:/tmp/read.hex:i")}));

        // Explicit formats are never rewritten; Auto is resolved by extension.
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("s"), QStringLiteral("/tmp/x.hex"), false),
                 QStringLiteral("s"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("r"), QStringLiteral("/tmp/x.hex"), true),
                 QStringLiteral("r"));
        // Auto by extension
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x.hex"), false),
                 QStringLiteral("i"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x.HEX"), false),
                 QStringLiteral("i"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x.eep"), true),
                 QStringLiteral("r"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x.EEP"), true),
                 QStringLiteral("r"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("w"), QStringLiteral("a"), QStringLiteral("/tmp/x.eep"), true),
                 QStringLiteral("r"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x.bin"), false),
                 QStringLiteral("r"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x.srec"), false),
                 QStringLiteral("s"));
        // No/unknown extension: Flash -> Intel HEX, EEPROM -> raw binary
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x"), false),
                 QStringLiteral("i"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x"), true),
                 QStringLiteral("r"));
        QCOMPARE(CmdLine::fileFormat(QStringLiteral("r"), QStringLiteral("a"), QStringLiteral("/tmp/x.dump"), true),
                 QStringLiteral("r"));
    }

    void eepromReadUsesConfiguredFormat()
    {
        CmdLineState s = baseState();
        s.eepromFile = QStringLiteral("/tmp/eeprom.bin");
        s.eepromFileOperation = QStringLiteral("r");
        s.eepromFileFormat = QStringLiteral("r");
        const auto g = CmdLine::generateEEPROM(s);
        QCOMPARE(g.display, QStringLiteral("-c usbasp -p t13 -U eeprom:r:\"/tmp/eeprom.bin\":r "));
    }

    void allFlagsInOrder()
    {
        CmdLineState s = baseState();
        s.disableVerify = true;
        s.disableFlashErase = true;
        s.eraseFlashAndEEPROM = true;
        s.doNotWrite = true;
        s.additionalSettings = QStringLiteral("-q -q");
        s.flashFile = QStringLiteral("/tmp/a.hex");
        s.eepromFile = QStringLiteral("/tmp/e.hex");
        s.flashFileOperation = QStringLiteral("w");
        s.eepromFileOperation = QStringLiteral("v");
        s.setFuses = true;
        s.lowFuse = QStringLiteral("0x6A");
        s.highFuse = QStringLiteral("0xFF");
        s.exFuse = QStringLiteral("0xFB");
        s.setLock = true;
        s.lockSetting = QStringLiteral(" 0x3F ");
        s.force = true;
        s.verbosity = 2;

        const auto g = CmdLine::generate(s);
        const QString expected = QStringLiteral(
            "-c usbasp -p t13 -F -v -v -V -D -e -n -q -q "
            "-U flash:w:\"/tmp/a.hex\":i -U eeprom:v:\"/tmp/e.hex\":i "
            "-U lfuse:w:0x6A:m -U hfuse:w:0xFF:m -U efuse:w:0xFB:m -U lock:w:0x3F:m ");
        QCOMPARE(g.display, expected);
        QVERIFY(g.args.contains(QStringLiteral("lock:w:0x3F:m")));
    }

    void additionalArgsAreTokenized()
    {
        CmdLineState s = baseState();
        s.additionalSettings = QStringLiteral("-U flash:r:\"/tmp/x y.hex\":i");
        s.flashFile = QStringLiteral("/tmp/my file.hex");
        const auto g = CmdLine::generateFlash(s);
        QVERIFY(g.display.startsWith(
            QStringLiteral("-c usbasp -p t13 -U flash:r:\"/tmp/x y.hex\":i -U flash:w:\"/tmp/my file.hex\":i ")));
        QVERIFY(g.args.contains(QStringLiteral("flash:w:/tmp/my file.hex:i")));
        QVERIFY(g.args.contains(QStringLiteral("flash:r:/tmp/x y.hex:i")));
    }

    void readSignatureKeepsAdditionalAndForcesM8()
    {
        CmdLineState s = baseState();
        s.additionalSettings = QStringLiteral("-D");
        s.force = true;
        s.verbosity = 1;
        const auto g = CmdLine::generateReadSig(s);
        QCOMPARE(g.display, QStringLiteral("-c usbasp -F -v -D -p m8 "));
        QCOMPARE(g.args, QStringList({QStringLiteral("-c"), QStringLiteral("usbasp"),
                                      QStringLiteral("-F"), QStringLiteral("-v"),
                                      QStringLiteral("-D"), QStringLiteral("-p"),
                                      QStringLiteral("m8")}));
    }

    void readFusesLockTypes()
    {
        CmdLineState s = baseState();
        const auto g = CmdLine::generateReadFusesLock(
            s, {FuseLockType::Hfuse, FuseLockType::Lfuse, FuseLockType::Efuse});
        QCOMPARE(g.display,
                 QStringLiteral("-c usbasp -p t13 -U hfuse:r:-:h -U lfuse:r:-:h -U efuse:r:-:h "));

        const auto gl = CmdLine::generateReadFusesLock(s, {FuseLockType::Lock});
        QCOMPARE(gl.display, QStringLiteral("-c usbasp -p t13 -U lock:r:-:h "));
    }

    void writeFusesRespectsMemoryTypes()
    {
        CmdLineState s = baseState();
        s.lowFuse = QStringLiteral("0x6A");
        s.highFuse = QStringLiteral("0xFF");
        s.exFuse = QStringLiteral("0xFB");
        auto g = CmdLine::generateWriteFuses(s);
        QCOMPARE(g.display,
                 QStringLiteral("-c usbasp -p t13 -U lfuse:w:0x6A:m -U hfuse:w:0xFF:m -U efuse:w:0xFB:m "));

        // Only a single "fuse" byte (e.g. ATtiny13 style parts in other configs)
        CmdLineState s2 = baseState();
        s2.mcuMemoryTypes = {QStringLiteral("fuse"), QStringLiteral("lock")};
        s2.lowFuse = QStringLiteral("0x5A");
        g = CmdLine::generateWriteFuses(s2);
        QCOMPARE(g.display, QStringLiteral("-c usbasp -p t13 -U fuse:w:0x5A:m "));

        // Empty fuse values are skipped
        CmdLineState s3 = baseState();
        s3.lowFuse = QStringLiteral("  ");
        g = CmdLine::generateWriteFuses(s3);
        QCOMPARE(g.display, QStringLiteral("-c usbasp -p t13 "));
    }

    void writeLockTrimsValue()
    {
        CmdLineState s = baseState();
        s.lockSetting = QStringLiteral(" 0x3F ");
        const auto g = CmdLine::generateWriteLock(s);
        QCOMPARE(g.display, QStringLiteral("-c usbasp -p t13 -U lock:w:0x3F:m "));
    }

    void eepromUsesRawFormatByDefault()
    {
        CmdLineState s = baseState();
        s.flashFile = QStringLiteral("/tmp/dump.hex");
        s.flashFileOperation = QStringLiteral("r");
        s.flashFileFormat = QStringLiteral("a");
        s.eepromFile = QStringLiteral("/tmp/dump.eep");
        s.eepromFileOperation = QStringLiteral("r");
        s.eepromFileFormat = QStringLiteral("a");
        const auto g = CmdLine::generate(s);
        QVERIFY2(g.display.contains(QStringLiteral("-U flash:r:\"/tmp/dump.hex\":i ")),
                 qPrintable(g.display));
        QVERIFY2(g.display.contains(QStringLiteral("-U eeprom:r:\"/tmp/dump.eep\":r ")),
                 qPrintable(g.display));
        QVERIFY(g.args.contains(QStringLiteral("flash:r:/tmp/dump.hex:i")));
        QVERIFY(g.args.contains(QStringLiteral("eeprom:r:/tmp/dump.eep:r")));

        // Explicit Intel HEX for EEPROM (.hex) is respected
        s.eepromFile = QStringLiteral("/tmp/dump_eeprom.hex");
        const auto g2 = CmdLine::generate(s);
        QVERIFY2(g2.display.contains(QStringLiteral("-U eeprom:r:\"/tmp/dump_eeprom.hex\":i ")),
                 qPrintable(g2.display));
    }

    void formatMismatchChecks()
    {
        // Explicit format contradicting the extension
        QString expected;
        QVERIFY(CmdLine::formatMismatch(QStringLiteral("i"), QStringLiteral("/tmp/e.eep"), true, &expected));
        QCOMPARE(expected, QStringLiteral("r"));
        QVERIFY(CmdLine::formatMismatch(QStringLiteral("r"), QStringLiteral("/tmp/f.hex"), false, &expected));
        QCOMPARE(expected, QStringLiteral("i"));
        QVERIFY(CmdLine::formatMismatch(QStringLiteral("i"), QStringLiteral("/tmp/f.srec"), false, &expected));
        QCOMPARE(expected, QStringLiteral("s"));

        // Matching combinations and Auto never mismatch
        QVERIFY(!CmdLine::formatMismatch(QStringLiteral("i"), QStringLiteral("/tmp/f.hex"), false));
        QVERIFY(!CmdLine::formatMismatch(QStringLiteral("r"), QStringLiteral("/tmp/e.EEP"), true));
        QVERIFY(!CmdLine::formatMismatch(QStringLiteral("a"), QStringLiteral("/tmp/e.eep"), true));
        QVERIFY(!CmdLine::formatMismatch(QStringLiteral("i"), QStringLiteral("/tmp/e.eep"), true)
                == false); // explicit i + .eep mismatches
        // Unknown / no extension never mismatches
        QVERIFY(!CmdLine::formatMismatch(QStringLiteral("i"), QStringLiteral("/tmp/f.dump"), false));
        QVERIFY(!CmdLine::formatMismatch(QStringLiteral("r"), QStringLiteral("/tmp/noext"), true));
        QVERIFY(!CmdLine::formatMismatch(QStringLiteral("i"), QString(), false));
    }

    void conflictingReadTargets()
    {
        CmdLineState s = baseState();
        s.flashFile = QStringLiteral("/tmp/dump.hex");
        s.eepromFile = QStringLiteral("/tmp/dump.hex");
        s.flashFileOperation = QStringLiteral("r");
        s.eepromFileOperation = QStringLiteral("r");
        QVERIFY(CmdLine::conflictingReadTargets(s));

        // Path normalization: same file written differently
        s.flashFile = QStringLiteral("/tmp/dump.hex");
        s.eepromFile = QStringLiteral("/tmp/./dump.hex");
        QVERIFY(CmdLine::conflictingReadTargets(s));

        // At least one read + same path (flash write from the file, eeprom read into it)
        s.flashFileOperation = QStringLiteral("w");
        s.eepromFileOperation = QStringLiteral("r");
        QVERIFY(CmdLine::conflictingReadTargets(s));

        // Different files -> no conflict
        s.eepromFile = QStringLiteral("/tmp/eeprom.hex");
        s.flashFileOperation = QStringLiteral("r");
        QVERIFY(!CmdLine::conflictingReadTargets(s));

        // Same file but no reads (both write/verify) -> allowed
        s.eepromFile = QStringLiteral("/tmp/dump.hex");
        s.flashFileOperation = QStringLiteral("w");
        s.eepromFileOperation = QStringLiteral("v");
        QVERIFY(!CmdLine::conflictingReadTargets(s));

        // Missing file names -> no conflict
        CmdLineState empty = baseState();
        empty.flashFileOperation = QStringLiteral("r");
        empty.eepromFileOperation = QStringLiteral("r");
        QVERIFY(!CmdLine::conflictingReadTargets(empty));
        empty.flashFile = QStringLiteral("/tmp/a.hex");
        QVERIFY(!CmdLine::conflictingReadTargets(empty));
    }

    void noProgrammerOrMcuOmitsOptions()
    {
        CmdLineState s;
        const auto g = CmdLine::generate(s);
        QCOMPARE(g.display, QString());
        QCOMPARE(g.args, QStringList());
    }

    void programmerWithoutMcu()
    {
        CmdLineState s = baseState();
        s.hasMcu = false;
        s.mcuId.clear();
        s.mcuMemoryTypes.clear();
        const auto g = CmdLine::generateFlash(s);
        QCOMPARE(g.display, QStringLiteral("-c usbasp "));
    }
};

QTEST_MAIN(TestCmdLine)
#include "test_cmdline.moc"
