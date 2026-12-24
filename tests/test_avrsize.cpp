// AvrProgQT - tests for AvrSize (port of Avr-size.cs)
#include "core/AvrSize.h"
#include "core/Paths.h"
#include "testutil.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace avrprogqt;

class TestAvrSize : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QVERIFY(testutil::loadEnglish()); }

    void parseOutputRealSample()
    {
        const QString out = QStringLiteral(
            "   text\t   data\t    bss\t    dec\t    hex\tfilename\n"
            "      0\t    716\t      0\t    716\t    2cc\tfirmware/attiny13_flash.hex\n");
        QCOMPARE(AvrSize::parseOutput(out), 716);

        const QString out2 = QStringLiteral(
            "   text    data     bss     dec     hex filename\n"
            "   1024      56       0    1080     438 /tmp/x.hex\n");
        QCOMPARE(AvrSize::parseOutput(out2), 1080);
    }

    void parseOutputInvalid()
    {
        QCOMPARE(AvrSize::parseOutput(QString()), AvrSize::INVALID);
        QCOMPARE(AvrSize::parseOutput(QStringLiteral("garbage")), AvrSize::INVALID);
        QCOMPARE(AvrSize::parseOutput(QStringLiteral("header only\n")), AvrSize::INVALID);
        QCOMPARE(AvrSize::parseOutput(QStringLiteral("header\nonlyonecolumn\n")), AvrSize::INVALID);
        QCOMPARE(AvrSize::parseOutput(QStringLiteral("\n\n")), AvrSize::INVALID);
    }

    void wrongPathFallsBackToAutoDetection()
    {
        testutil::LogCollector lc;
        AvrSize avr(lc.log);
        avr.load(QStringLiteral("/nonexistent/avr-size"));
        const QString autoBin = paths::resolveAvrSize(QString());
        if (!autoBin.isEmpty()) {
            QVERIFY(avr.isAvailable());
            QCOMPARE(avr.binary(), autoBin);
            QVERIFY2(lc.contains(QStringLiteral("Cannot use '/nonexistent/avr-size'")), qPrintable(lc.all()));
        } else {
            QVERIFY(!avr.isAvailable());
            QVERIFY(lc.contains(QStringLiteral("avr-size is missing!")));
        }
    }

    void missingBinaryLogsErrorWithoutPath()
    {
        // No avr-size anywhere: explicit wrong path cannot fall back either.
        const QByteArray oldPath = qgetenv("PATH");
        qputenv("PATH", QByteArray());
        testutil::LogCollector lc;
        AvrSize avr(lc.log);
        avr.load(QStringLiteral("/nonexistent/avr-size"));
        qputenv("PATH", oldPath);

        if (!paths::resolveAvrSize(QString()).isEmpty())
            QSKIP("avr-size is still resolvable without PATH (present next to the test binary)");
        QVERIFY(!avr.isAvailable());
        QVERIFY2(lc.contains(QStringLiteral("avr-size is missing!")), qPrintable(lc.all()));
        QCOMPARE(avr.size(QStringLiteral("/tmp/whatever.hex")), AvrSize::INVALID);
    }

    void fakeBinaryMeasure()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString file = dir.filePath(QStringLiteral("firmware.hex"));
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(":00000001FF\n");
        f.close();

        testutil::LogCollector lc;
        AvrSize avr(lc.log);
        avr.load(testutil::testsDir() + QStringLiteral("/scripts/fake-avr-size"));
        QVERIFY(avr.isAvailable());
        QCOMPARE(avr.size(file), 716);
        QCOMPARE(avr.size(dir.filePath(QStringLiteral("missing.hex"))), AvrSize::INVALID);
        QCOMPARE(avr.size(QString()), AvrSize::INVALID);
    }

    void rawBinaryUsesFileSize()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString eep = dir.filePath(QStringLiteral("eeprom.eep"));
        {
            QFile f(eep);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(64, '\xFF'));
        }

        testutil::LogCollector lc;
        AvrSize avr(lc.log);
        avr.load(testutil::testsDir() + QStringLiteral("/scripts/fake-avr-size"));
        QCOMPARE(avr.size(eep), 64);
        QCOMPARE(avr.size(dir.filePath(QStringLiteral("missing.eep"))), AvrSize::INVALID);

        // Raw binary size does not require avr-size at all.
        const QByteArray oldPath = qgetenv("PATH");
        qputenv("PATH", QByteArray());
        AvrSize noTool(lc.log);
        noTool.load(QStringLiteral("/nonexistent/avr-size"));
        qputenv("PATH", oldPath);
        QVERIFY(!noTool.isAvailable());
        QCOMPARE(noTool.size(eep), 64);

        // Intel HEX still goes through avr-size (fake returns 716).
        const QString hex = dir.filePath(QStringLiteral("flash.hex"));
        {
            QFile f(hex);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(":00000001FF\n");
        }
        QCOMPARE(avr.size(hex), 716);
    }

    void autoDetectedRealBinary()
    {
        const QString binary = paths::resolveAvrSize(QString());
        if (binary.isEmpty())
            QSKIP("avr-size is not installed on this machine");
        testutil::LogCollector lc;
        AvrSize avr(lc.log);
        avr.load(QString());
        QVERIFY(avr.isAvailable());
        QVERIFY(avr.binary().endsWith(QStringLiteral("avr-size")));
    }
};

QTEST_MAIN(TestAvrSize)
#include "test_avrsize.moc"
