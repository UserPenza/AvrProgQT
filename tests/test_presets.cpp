// AvrProgQT - tests for Presets (port of Presets.cs)
#include "core/Presets.h"
#include "testutil.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace avrprogqt;

class TestPresets : public QObject
{
    Q_OBJECT

private:
    static QByteArray defaultXml()
    {
        QFile f(testutil::dataDir() + QStringLiteral("/presets.xml"));
        if (!f.open(QIODevice::ReadOnly))
            return {};
        return f.readAll();
    }

private slots:
    void parsesDefaultPresets()
    {
        const QByteArray data = defaultXml();
        QVERIFY(!data.isEmpty());
        bool ok = false;
        QString err;
        const QList<PresetData> items = Presets::parseXml(data, &ok, &err);
        QVERIFY2(ok, qPrintable(err));
        QCOMPARE(items.size(), 10);
        QCOMPARE(items.first().name, QStringLiteral("Default"));
        QVERIFY(items.first().programmer.isEmpty());
        QCOMPARE(items.first().flashFormat, QStringLiteral("a"));
        QCOMPARE(items.first().flashOp, QStringLiteral("w"));
        QCOMPARE(items.first().verbosity, 0);

        const PresetData *leonardo = nullptr;
        const PresetData *barebones = nullptr;
        for (const PresetData &p : items) {
            if (p.name == QLatin1String("Arduino Leonardo / Pro Micro (ATmega32U4)"))
                leonardo = &p;
            if (p.name == QLatin1String("ATmega328P barebones (16MHz)"))
                barebones = &p;
        }
        QVERIFY(leonardo);
        QCOMPARE(leonardo->programmer, QStringLiteral("avr109"));
        QCOMPARE(leonardo->mcu, QStringLiteral("m32u4"));
        QCOMPARE(leonardo->port, QStringLiteral("COM1"));
        QCOMPARE(leonardo->baud, QStringLiteral("115200"));
        QCOMPARE(leonardo->lfuse, QStringLiteral("0xFF"));
        QCOMPARE(leonardo->hfuse, QStringLiteral("0xD8"));
        QCOMPARE(leonardo->efuse, QStringLiteral("0xCB"));

        QVERIFY(barebones);
        QCOMPARE(barebones->programmer, QStringLiteral("usbasp"));
        QCOMPARE(barebones->mcu, QStringLiteral("m328p"));
        QVERIFY(barebones->port.isEmpty());
        QVERIFY(barebones->baud.isEmpty());
    }

    void roundTripAllFields()
    {
        PresetData p;
        p.name = QStringLiteral("Тест «пресет», #1 & <xml>");
        p.programmer = QStringLiteral("usbasp");
        p.mcu = QStringLiteral("t13");
        p.port = QStringLiteral("/dev/ttyUSB0");
        p.baud = QStringLiteral("115200");
        p.bitclock = QStringLiteral("2.66");
        p.flashFile = QStringLiteral("/tmp/my file.hex");
        p.flashFormat = QStringLiteral("i");
        p.flashOp = QStringLiteral("r");
        p.EEPROMFile = QStringLiteral("/tmp/eep eep.bin");
        p.EEPROMFormat = QStringLiteral("r");
        p.EEPROMOp = QStringLiteral("v");
        p.force = true;
        p.disableVerify = true;
        p.disableFlashErase = true;
        p.eraseFlashAndEEPROM = true;
        p.doNotWrite = true;
        p.lfuse = QStringLiteral("0x6A");
        p.hfuse = QStringLiteral("0xFF");
        p.efuse = QStringLiteral("0xFB");
        p.setFuses = true;
        p.lockBits = QStringLiteral("0x3F");
        p.setLock = true;
        p.additional = QStringLiteral("-q -q");
        p.verbosity = 3;

        const QByteArray xml = Presets::toXml({p});
        bool ok = false;
        QString err;
        const QList<PresetData> parsed = Presets::parseXml(xml, &ok, &err);
        QVERIFY2(ok, qPrintable(err));
        QCOMPARE(parsed.size(), 1);
        QCOMPARE(parsed.first(), p);
    }

    void defaultsForMissingFields()
    {
        bool ok = false;
        const QList<PresetData> items = Presets::parseXml(
            QByteArray("<ArrayOfPreset><Preset><name>X</name></Preset></ArrayOfPreset>"), &ok);
        QVERIFY(ok);
        QCOMPARE(items.size(), 1);
        QCOMPARE(items.first().name, QStringLiteral("X"));
        QCOMPARE(items.first().flashFormat, QStringLiteral("a"));
        QCOMPARE(items.first().flashOp, QStringLiteral("w"));
        QCOMPARE(items.first().EEPROMFormat, QStringLiteral("a"));
        QCOMPARE(items.first().EEPROMOp, QStringLiteral("w"));
        QCOMPARE(items.first().verbosity, 0);
        QVERIFY(!items.first().force);
    }

    void malformedXmlFails()
    {
        bool ok = true;
        QString err;
        const QList<PresetData> items = Presets::parseXml(QByteArray("<ArrayOfPreset><Preset>"), &ok, &err);
        QVERIFY(!ok);
        QVERIFY(!err.isEmpty());
        QVERIFY(items.isEmpty());
    }

    void addBumpAndRemove()
    {
        Presets presets(QStringLiteral("/tmp/unused-presets.xml"));
        PresetData a(QStringLiteral("First"));
        PresetData d(QStringLiteral("Default"));
        PresetData b(QStringLiteral("Second"));
        presets.add(a);
        presets.add(b);
        QCOMPARE(presets.items().size(), 2);
        presets.add(d);
        QCOMPARE(presets.items().first().name, QStringLiteral("Default"));

        QVERIFY(presets.findByName(QStringLiteral("Second")) != nullptr);
        QVERIFY(presets.findByName(QStringLiteral("Nope")) == nullptr);
        QVERIFY(presets.removeByName(QStringLiteral("First")));
        QVERIFY(!presets.removeByName(QStringLiteral("First")));
        QCOMPARE(presets.items().size(), 2);
        QCOMPARE(presets.items().first().name, QStringLiteral("Default"));
    }

    void saveAndLoadFile()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("sub/dir/presets.xml"));

        Presets out(path);
        PresetData def(QStringLiteral("Default"));
        PresetData custom(QStringLiteral("Мой пресет"));
        custom.programmer = QStringLiteral("usbasp");
        custom.mcu = QStringLiteral("t13");
        custom.lfuse = QStringLiteral("0x6A");
        out.add(custom);
        out.add(def);

        QString err;
        QVERIFY2(out.save(&err), qPrintable(err));
        QVERIFY(QFile::exists(path));

        Presets in(path);
        QVERIFY2(in.load(&err), qPrintable(err));
        QCOMPARE(in.items().size(), 2);
        QCOMPARE(in.items().first().name, QStringLiteral("Default"));
        const PresetData *p = in.findByName(QStringLiteral("Мой пресет"));
        QVERIFY(p);
        QCOMPARE(p->programmer, QStringLiteral("usbasp"));
        QCOMPARE(p->lfuse, QStringLiteral("0x6A"));

        // Loading a missing file is not an error, list stays empty
        Presets missing(dir.filePath(QStringLiteral("missing.xml")));
        QVERIFY(missing.load(&err));
        QVERIFY(missing.items().isEmpty());
    }

    void saveErrorIsReported()
    {
        Presets p(QStringLiteral("/proc/avrprogqt-impossible/presets.xml"));
        QString err;
        QVERIFY(!p.save(&err));
        QVERIFY(!err.isEmpty());
    }

    void loadCorruptFileFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("bad.xml"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not xml at all");
        f.close();

        Presets p(path);
        QString err;
        QVERIFY(!p.load(&err));
        QVERIFY(!err.isEmpty());
        QVERIFY(p.items().isEmpty());
    }
};

QTEST_MAIN(TestPresets)
#include "test_presets.moc"
