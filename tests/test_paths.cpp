// AvrProgQT - tests for ResourcePaths (paths resolution)
#include "core/Paths.h"
#include "testutil.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace avrprogqt;

class TestPaths : public QObject
{
    Q_OBJECT

private slots:
    void dataDirFindsBundledData()
    {
        qunsetenv("AVRPROGQT_DATA_DIR");
        const QString dir = paths::dataDir();
        QVERIFY(!dir.isEmpty());
        QVERIFY(QFile::exists(dir + QStringLiteral("/bits.xml")));
        QVERIFY(QFile::exists(dir + QStringLiteral("/presets.xml")));
        QVERIFY(QFile::exists(dir + QStringLiteral("/Languages/english.xml")));
        QVERIFY(QFile::exists(dir + QStringLiteral("/Languages/_meta.xml")));
    }

    void dataDirEnvOverride()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile f(dir.filePath(QStringLiteral("bits.xml")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("<fuseBits/>");
        f.close();

        qputenv("AVRPROGQT_DATA_DIR", dir.path().toUtf8());
        QCOMPARE(paths::dataDir(), dir.path());
        qunsetenv("AVRPROGQT_DATA_DIR");

        // An invalid override is ignored
        qputenv("AVRPROGQT_DATA_DIR", "/nonexistent/data-dir");
        QVERIFY(paths::dataDir() != QLatin1String("/nonexistent/data-dir"));
        qunsetenv("AVRPROGQT_DATA_DIR");
    }

    void configuredPathsPassThrough()
    {
        QCOMPARE(paths::resolveAvrdudeConf(QStringLiteral("/custom/avrdude.conf")),
                 QStringLiteral("/custom/avrdude.conf"));
        QCOMPARE(paths::resolveAvrdude(QStringLiteral("/custom/avrdude")),
                 QStringLiteral("/custom/avrdude"));
        QCOMPARE(paths::resolveAvrSize(QStringLiteral("/custom/avr-size")),
                 QStringLiteral("/custom/avr-size"));
    }

    void findInPath()
    {
        QVERIFY(!paths::findInPath(QStringLiteral("sh")).isEmpty());
        QVERIFY(paths::findInPath(QStringLiteral("avrprogqt-no-such-binary-xyz")).isEmpty());
    }

    void autoDetection()
    {
        const QString conf = paths::resolveAvrdudeConf(QString());
        // The resolver must either find a real file or report an empty path
        // (never a bogus one); on a machine without AVRDUDE all are empty.
        if (!conf.isEmpty())
            QVERIFY(QFile::exists(conf));

        const QString avrdude = paths::resolveAvrdude(QString());
        if (!avrdude.isEmpty())
            QVERIFY(QFile::exists(avrdude));

        const QString size = paths::resolveAvrSize(QString());
        if (!size.isEmpty())
            QVERIFY(QFile::exists(size));
    }

    void portableMarker()
    {
        // portableBaseDir is the application dir in tests; we only test the
        // env-based override to avoid writing next to the test binary.
        qputenv("AVRPROGQT_PORTABLE", "0");
        qunsetenv("APPIMAGE");
        QVERIFY(!paths::isPortable());
        qputenv("AVRPROGQT_PORTABLE", "1");
        QVERIFY(paths::isPortable());
        qunsetenv("AVRPROGQT_PORTABLE");
    }
};

QTEST_MAIN(TestPaths)
#include "test_paths.moc"
