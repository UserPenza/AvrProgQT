// AvrProgQT - tests for Settings (QSettings INI, port of Config.cs)
#include "core/Paths.h"
#include "core/Settings.h"
#include "testutil.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace avrprogqt;

class TestSettings : public QObject
{
    Q_OBJECT

private slots:
    void defaults()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Settings s(dir.filePath(QStringLiteral("AvrProgQT.conf")));
        QCOMPARE(s.version(), 1);
        QVERIFY(s.toolTips());
        QVERIFY(s.usePreviousSettings());
        QCOMPARE(s.language(), QStringLiteral("english"));
        QVERIFY(s.avrdudeLoc().isEmpty());
        QVERIFY(s.avrdudeConfLoc().isEmpty());
        QVERIFY(s.avrSizeLoc().isEmpty());
        QVERIFY(s.hiddenMCUs().isEmpty());
        QVERIFY(s.hiddenProgrammers().isEmpty());
        QVERIFY(!s.hasWindowRect());

        const PresetData p = s.previousSettings();
        QCOMPARE(p.flashFormat, QStringLiteral("a"));
        QCOMPARE(p.flashOp, QStringLiteral("w"));
        QCOMPARE(p.EEPROMFormat, QStringLiteral("a"));
        QCOMPARE(p.EEPROMOp, QStringLiteral("w"));
        QCOMPARE(p.verbosity, 0);
        QVERIFY(p.programmer.isEmpty());
        QVERIFY(!p.force);
    }

    void roundTripAllValues()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("AvrProgQT.conf"));

        PresetData prev;
        prev.programmer = QStringLiteral("usbasp");
        prev.mcu = QStringLiteral("t13");
        prev.port = QStringLiteral("/dev/ttyUSB0");
        prev.baud = QStringLiteral("115200");
        prev.bitclock = QStringLiteral("2.66");
        prev.flashFile = QStringLiteral("/tmp/прошивка с пробелами.hex");
        prev.flashFormat = QStringLiteral("i");
        prev.flashOp = QStringLiteral("r");
        prev.EEPROMFile = QStringLiteral("/tmp/eep,comma,quote\"q.bin");
        prev.EEPROMFormat = QStringLiteral("r");
        prev.EEPROMOp = QStringLiteral("v");
        prev.force = true;
        prev.disableVerify = true;
        prev.disableFlashErase = true;
        prev.eraseFlashAndEEPROM = true;
        prev.doNotWrite = true;
        prev.lfuse = QStringLiteral("0x6A");
        prev.hfuse = QStringLiteral("0xFF");
        prev.efuse = QStringLiteral("0xFB");
        prev.setFuses = true;
        prev.lockBits = QStringLiteral("0x3F");
        prev.setLock = true;
        prev.additional = QStringLiteral("-q -q");
        prev.verbosity = 4;

        {
            Settings s(path);
            s.setToolTips(false);
            s.setUsePreviousSettings(false);
            s.setAvrdudeLoc(QStringLiteral("/home/user/avrdude"));
            s.setAvrdudeConfLoc(QStringLiteral("/home/user/avrdude.conf"));
            s.setAvrSizeLoc(QStringLiteral("/usr/bin/avr-size"));
            s.setLanguage(QStringLiteral("russian"));
            s.setHiddenMCUs({QStringLiteral("m8"), QStringLiteral("тест"), QStringLiteral("a,b"),
                             QStringLiteral("c\"d"), QStringLiteral("e f")});
            s.setHiddenProgrammers({QStringLiteral("usbasp"), QStringLiteral("comma,prog")});
            s.setWindowRect(QPoint(120, 240), QSize(1000, 800));
            s.setPreviousSettings(prev);
            QVERIFY(s.sync());
        }

        Settings r(path);
        QCOMPARE(r.version(), 1);
        QVERIFY(!r.toolTips());
        QVERIFY(!r.usePreviousSettings());
        QCOMPARE(r.avrdudeLoc(), QStringLiteral("/home/user/avrdude"));
        QCOMPARE(r.avrdudeConfLoc(), QStringLiteral("/home/user/avrdude.conf"));
        QCOMPARE(r.avrSizeLoc(), QStringLiteral("/usr/bin/avr-size"));
        QCOMPARE(r.language(), QStringLiteral("russian"));
        QCOMPARE(r.hiddenMCUs(), QStringList({QStringLiteral("m8"), QStringLiteral("тест"),
                                              QStringLiteral("a,b"), QStringLiteral("c\"d"),
                                              QStringLiteral("e f")}));
        QCOMPARE(r.hiddenProgrammers(), QStringList({QStringLiteral("usbasp"), QStringLiteral("comma,prog")}));
        QVERIFY(r.hasWindowRect());
        QCOMPARE(r.windowRect().topLeft(), QPoint(120, 240));
        QCOMPARE(r.windowRect().size(), QSize(1000, 800));
        QCOMPARE(r.previousSettings(), prev);

        // Key layout per TASK.md §8.1.1
        QCOMPARE(r.raw().value(QStringLiteral("window/width")).toInt(), 1000);
        QCOMPARE(r.raw().value(QStringLiteral("previousSettings/flashFile")).toString(),
                 QStringLiteral("/tmp/прошивка с пробелами.hex"));
        QCOMPARE(r.raw().value(QStringLiteral("previousSettings/verbosity")).toInt(), 4);
        QCOMPARE(r.raw().value(QStringLiteral("version")).toInt(), 1);
        QVERIFY(r.status() == QSettings::NoError);
    }

    void partialIniUsesDefaults()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("AvrProgQT.conf"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[General]\n"
                "unknownKey=foo\n"
                "language=russian\n"
                "\n[previousSettings]\n"
                "programmer=usbasp\n");
        f.close();

        Settings s(path);
        QCOMPARE(s.language(), QStringLiteral("russian"));
        QVERIFY(s.toolTips());
        const PresetData p = s.previousSettings();
        QCOMPARE(p.programmer, QStringLiteral("usbasp"));
        QCOMPARE(p.flashFormat, QStringLiteral("a"));
        QCOMPARE(p.verbosity, 0);
    }

    void corruptFileDoesNotCrash()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("AvrProgQT.conf"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray("\x01\x02\x03 not an ini file {{{", 23));
        f.close();

        Settings s(path);
        QCOMPARE(s.language(), QStringLiteral("english"));
        QVERIFY(s.sync());
        QCOMPARE(s.language(), QStringLiteral("english"));
    }

    void missingDirectoryIsCreatedOnSync()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("deep/nested/AvrProgQT.conf"));
        Settings s(path);
        s.setLanguage(QStringLiteral("russian"));
        QVERIFY(s.sync());
        QVERIFY(QFile::exists(path));
    }

    void portableAndXdgPaths()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // XDG config dir override
        qputenv("AVRPROGQT_CONFIG_DIR", dir.path().toUtf8());
        qunsetenv("AVRPROGQT_PORTABLE");
        QCOMPARE(paths::configFile(), dir.filePath(QStringLiteral("AvrProgQT.conf")));
        QCOMPARE(paths::presetsFile(), dir.filePath(QStringLiteral("presets.xml")));

        // Portable mode uses the portable base directory
        qputenv("AVRPROGQT_PORTABLE", "1");
        const QString base = paths::portableBaseDir();
        QCOMPARE(paths::configFile(), base + QStringLiteral("/AvrProgQT.ini"));
        QCOMPARE(paths::presetsFile(), base + QStringLiteral("/presets.xml"));

        qunsetenv("AVRPROGQT_PORTABLE");
        qunsetenv("AVRPROGQT_CONFIG_DIR");
    }
};

QTEST_MAIN(TestSettings)
#include "test_settings.moc"
