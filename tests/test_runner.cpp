// AvrProgQT - tests for AvrdudeRunner (port of Executable.cs / Avrdude.cs process code)
#include "core/AvrdudeRunner.h"
#include "core/CmdLine.h"
#include "testutil.h"

#include <QSignalSpy>
#include <QtTest>

using namespace avrprogqt;

class TestRunner : public QObject
{
    Q_OBJECT

private:
    static QString fakeAvrdude() { return testutil::testsDir() + QStringLiteral("/scripts/fake-avrdude"); }
    static QString testConf() { return testutil::testsDir() + QStringLiteral("/data/avrdude.conf"); }

    static CmdLine::Generated gen(const QStringList &args)
    {
        CmdLine::Generated g;
        g.args = args;
        g.display = args.join(QLatin1Char(' ')) + QLatin1Char(' ');
        return g;
    }

private slots:
    void initTestCase() { QVERIFY(testutil::loadEnglish()); }

    void parseVersion_data()
    {
        QTest::addColumn<QString>("input");
        QTest::addColumn<QString>("expected");

        QTest::newRow("8.3") << QStringLiteral("avrdude version 8.3 https://github.com/avrdudes/avrdude\n")
                             << QStringLiteral("8.3");
        QTest::newRow("8.1 with comma")
            << QStringLiteral("avrdude version 8.1, https://github.com/avrdudes/avrdude\n")
            << QStringLiteral("8.1");
        QTest::newRow("6.3") << QStringLiteral("some text\navrdude version 6.3, https://x\n")
                             << QStringLiteral("6.3");
        QTest::newRow("empty") << QString() << QString();
        QTest::newRow("no version") << QStringLiteral("Usage: avrdude\n") << QString();
        QTest::newRow("truncated") << QStringLiteral("avrdude version") << QString();
    }

    void parseVersion()
    {
        QFETCH(QString, input);
        QFETCH(QString, expected);
        QCOMPARE(AvrdudeRunner::parseVersion(input), expected);
    }

    void parseDetectedSignature_data()
    {
        QTest::addColumn<QString>("input");
        QTest::addColumn<QString>("expected");

        QTest::newRow("signature")
            << QStringLiteral("avrdude: Device signature = 1E 90 07\n") << QStringLiteral("1e9007");
        QTest::newRow("signature no error") << QStringLiteral("Device signature = 1E 95 0F\n")
                                            << QStringLiteral("1e950f");
        QTest::newRow("no signature no error") << QStringLiteral("all good\n")
                                               << QStringLiteral("1e9307");
        QTest::newRow("no signature with error")
            << QStringLiteral("avrdude: error: no response\n") << QString();
        QTest::newRow("no signature with fail") << QStringLiteral("initialization failed\n")
                                                << QStringLiteral("1e9307");
        QTest::newRow("empty") << QString() << QStringLiteral("1e9307");
        QTest::newRow("too short") << QStringLiteral("signature = ") << QStringLiteral("1e9307");
    }

    void parseDetectedSignature()
    {
        QFETCH(QString, input);
        QFETCH(QString, expected);
        QCOMPARE(AvrdudeRunner::parseDetectedSignature(input), expected);
    }

    void loadMissingBinary()
    {
        testutil::LogCollector lc;
        AvrdudeRunner runner(lc.log);
        runner.load(QStringLiteral("/nonexistent/avrdude"), testConf());
        QVERIFY(runner.binary().isEmpty());
        QVERIFY2(lc.contains(QStringLiteral("avrdude is missing!")), qPrintable(lc.all()));
        QCOMPARE(runner.detectVersion(), QString());
        QVERIFY(!runner.runConsole(gen({QStringLiteral("-c"), QStringLiteral("usbasp")})));
    }

    void versionFromFake()
    {
        testutil::LogCollector lc;
        AvrdudeRunner runner(lc.log);
        runner.load(fakeAvrdude(), testConf());
        QVERIFY(!runner.binary().isEmpty());
        QCOMPARE(runner.detectVersion(), QStringLiteral("8.3"));
        QCOMPARE(runner.version(), QStringLiteral("8.3"));
    }

    void runMemoryCapturesOutputAndPrependsConf()
    {
        testutil::LogCollector lc;
        AvrdudeRunner runner(lc.log);
        runner.load(fakeAvrdude(), testConf());

        QString out;
        QString err;
        int code = -1;
        bool done = false;
        QSignalSpy startedSpy(&runner, &AvrdudeRunner::processStarted);
        QSignalSpy finishedSpy(&runner, &AvrdudeRunner::processFinished);

        QVERIFY(runner.runMemory(gen({QStringLiteral("-U"), QStringLiteral("lfuse:r:-:h")}),
                                 [&](const QString &o, const QString &e, int c) {
                                     out = o;
                                     err = e;
                                     code = c;
                                     done = true;
                                 }));
        QTRY_VERIFY_WITH_TIMEOUT(done, 5000);
        QCOMPARE(code, 0);
        QCOMPARE(out.trimmed(), QStringLiteral("0x6A"));
        QVERIFY2(err.contains(QStringLiteral("-C ") + testConf()), qPrintable(err));
        QVERIFY2(err.contains(QStringLiteral("-U lfuse:r:-:h")), qPrintable(err));
        QCOMPARE(startedSpy.count(), 1);
        QCOMPARE(finishedSpy.count(), 1);
        QVERIFY(!runner.isRunning());
        QVERIFY(lc.contains(QStringLiteral(">>>: fake-avrdude -C ")));
    }

    void runMemoryFailureExitCode()
    {
        testutil::LogCollector lc;
        AvrdudeRunner runner(lc.log);
        runner.load(fakeAvrdude(), testConf());

        int code = 0;
        bool done = false;
        QString err;
        QVERIFY(runner.runMemory(gen({QStringLiteral("fail")}), [&](const QString &, const QString &e, int c) {
            err = e;
            code = c;
            done = true;
        }));
        QTRY_VERIFY_WITH_TIMEOUT(done, 5000);
        QCOMPARE(code, 1);
        QVERIFY2(err.contains(QStringLiteral("simulated failure")), qPrintable(err));
    }

    void runConsoleStreamsOutput()
    {
        testutil::LogCollector lc;
        AvrdudeRunner runner(lc.log);
        runner.load(fakeAvrdude(), testConf());

        QSignalSpy finishedSpy(&runner, &AvrdudeRunner::processFinished);
        QVERIFY(runner.runConsole(gen({QStringLiteral("-U"), QStringLiteral("hfuse:r:-:h")})));
        QTRY_COMPARE_WITH_TIMEOUT(finishedSpy.count(), 1, 5000);
        QVERIFY2(lc.contains(QStringLiteral("fake-avrdude args:")), qPrintable(lc.all()));
        QVERIFY2(lc.contains(QStringLiteral("0xFF")), qPrintable(lc.all()));
        QVERIFY(lc.contains(QStringLiteral("~ ~ ~ ~")));
    }

    void secondRunWhileBusyIsRejected()
    {
        testutil::LogCollector lc;
        AvrdudeRunner runner(lc.log);
        runner.load(fakeAvrdude(), testConf());

        QSignalSpy finishedSpy(&runner, &AvrdudeRunner::processFinished);
        QVERIFY(runner.runMemory(gen({QStringLiteral("sleep")}), nullptr));
        QTRY_VERIFY_WITH_TIMEOUT(runner.isRunning(), 2000);
        QVERIFY(!runner.runMemory(gen({QStringLiteral("-v")}), nullptr));
        QVERIFY(runner.kill());
        QTRY_COMPARE_WITH_TIMEOUT(finishedSpy.count(), 1, 5000);
        QVERIFY(!runner.isRunning());
        QVERIFY(!runner.kill());
    }

    void emptyArgsDoNotAddConf()
    {
        testutil::LogCollector lc;
        AvrdudeRunner runner(lc.log);
        runner.load(fakeAvrdude(), testConf());
        const AvrdudeRunner::Result r = AvrdudeRunner::runSync(runner.binary(), {}, 5000);
        QVERIFY(r.started);
        QVERIFY(r.finished);
        QVERIFY2(r.err.contains(QStringLiteral("avrdude version 8.3")), qPrintable(r.err));
    }
};

QTEST_MAIN(TestRunner)
#include "test_runner.moc"
