// AvrProgQT - optional hardware acceptance test (real USBasp + ATtiny13).
// Skipped unless AVRPROGQT_HW_TEST=1.
//
// Firmware to flash: $AVRPROGQT_HW_FIRMWARE (required for the flash write steps).
// Fuse write-back (same values as read) is enabled with AVRPROGQT_HW_WRITE_FUSES=1.
// Lock bits are only read (writing lock bits can disable further ISP access).
#include "core/AvrdudeConf.h"
#include "core/AvrdudeRunner.h"
#include "core/CmdLine.h"
#include "core/Settings.h"
#include "testutil.h"
#include "ui/MainWindow.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

using namespace avrprogqt;

namespace {

bool hwEnabled()
{
    return qgetenv("AVRPROGQT_HW_TEST") == "1";
}

QString firmwarePath()
{
    return QString::fromLocal8Bit(qgetenv("AVRPROGQT_HW_FIRMWARE"));
}

bool isBenignUsbaspWarning(const QString &err)
{
    QString log = err.toLower();
    log.remove(QStringLiteral("error: cannot set sck period"));
    return !log.contains(QStringLiteral("error:"));
}

QString runMemoryBlocking(AvrdudeRunner &runner, const CmdLine::Generated &gen, int *exitCode)
{
    QString out;
    QString err;
    int code = -1;
    bool done = false;
    if (!runner.runMemory(gen, [&](const QString &o, const QString &e, int c) {
            out = o;
            err = e;
            code = c;
            done = true;
        })) {
        if (exitCode)
            *exitCode = -1;
        return QStringLiteral("runMemory failed to start");
    }
    QElapsedTimer timer;
    timer.start();
    while (!done && timer.elapsed() < 60000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    if (!done) {
        runner.kill();
        if (exitCode)
            *exitCode = -1;
        return QStringLiteral("timeout");
    }
    if (exitCode)
        *exitCode = code;
    return err;
}

} // namespace

class TestHw : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        if (!hwEnabled())
            QSKIP("Hardware test disabled (set AVRPROGQT_HW_TEST=1)");
        QVERIFY2(testutil::loadEnglish(), "cannot load english translations");
        qputenv("AVRPROGQT_DATA_DIR", testutil::dataDir().toUtf8());
    }

    void cleanupTestCase() { qunsetenv("AVRPROGQT_DATA_DIR"); }

    void coreSignatureFusesAndFlash()
    {
        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(QString(), lc.log);
        QCOMPARE(conf.activeProgrammers(), 184);
        QCOMPARE(conf.activeMcus(), 392);

        AvrdudeRunner runner(lc.log);
        runner.load(QString(), QString()); // auto-detect
        QVERIFY2(!runner.binary().isEmpty(), "avrdude not found");
        QCOMPARE(runner.detectVersion(), QStringLiteral("8.3"));

        const MCU *t13 = nullptr;
        for (const auto &m : conf.mcus()) {
            if (m->id == QLatin1String("t13"))
                t13 = m.get();
        }
        QVERIFY(t13);
        QCOMPARE(t13->signature(), QStringLiteral("1e9007"));

        // 1. Signature detection (same command as the Detect button)
        CmdLineState state;
        state.hasProgrammer = true;
        state.programmerId = QStringLiteral("usbasp");
        int code = -1;
        QString err = runMemoryBlocking(runner, CmdLine::generateReadSig(state), &code);
        // AVRDUDE exits with code 1 here because "detect" asks for -p m8 but finds
        // another signature; AVRDUDESS (and AvrProgQT) only parse the output.
        QVERIFY2(code == 0 || code == 1, qPrintable(err));
        QVERIFY2(err.contains(QStringLiteral("Device signature")), qPrintable(err));
        const QString sig = AvrdudeRunner::parseDetectedSignature(err);
        QCOMPARE(sig, QStringLiteral("1e9007"));

        // 2. Read fuses and lock bits
        state.hasMcu = true;
        state.mcuId = t13->id;
        state.mcuMemoryTypes = t13->memoryTypes();
        QList<FuseLockType> fuseTypes;
        if (state.mcuMemoryTypes.contains(QStringLiteral("hfuse")))
            fuseTypes << FuseLockType::Hfuse;
        if (state.mcuMemoryTypes.contains(QStringLiteral("lfuse")))
            fuseTypes << FuseLockType::Lfuse;
        if (state.mcuMemoryTypes.contains(QStringLiteral("efuse")))
            fuseTypes << FuseLockType::Efuse;
        QVERIFY(!fuseTypes.isEmpty());

        QString out;
        err.clear();
        code = -1;
        bool done = false;
        QVERIFY(runner.runMemory(CmdLine::generateReadFusesLock(state, fuseTypes),
                                 [&](const QString &o, const QString &e, int c) {
                                     out = o;
                                     err = e;
                                     code = c;
                                     done = true;
                                 }));
        QTRY_VERIFY_WITH_TIMEOUT(done, 60000);
        QVERIFY2(code == 0, qPrintable(err));
        const QStringList fuseValues = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        QCOMPARE(fuseValues.size(), fuseTypes.size());
        for (const QString &v : fuseValues)
            QVERIFY(!v.trimmed().isEmpty());

        err = runMemoryBlocking(runner, CmdLine::generateReadFusesLock(state, {FuseLockType::Lock}), &code);
        QVERIFY2(code == 0, qPrintable(err));

        // Optional: write the same fuse values back (idempotent)
        if (qgetenv("AVRPROGQT_HW_WRITE_FUSES") == "1") {
            auto norm = [](QString v) {
                v = v.trimmed();
                if (v.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive))
                    return v;
                return QStringLiteral("0x") + v;
            };
            QString lf;
            QString hf;
            for (int i = 0; i < fuseValues.size(); ++i) {
                if (fuseTypes.at(i) == FuseLockType::Lfuse)
                    lf = norm(fuseValues.at(i));
                else if (fuseTypes.at(i) == FuseLockType::Hfuse)
                    hf = norm(fuseValues.at(i));
            }
            state.lowFuse = lf;
            state.highFuse = hf;
            err = runMemoryBlocking(runner, CmdLine::generateWriteFuses(state), &code);
            QVERIFY2(code == 0, qPrintable(err));
            QVERIFY(lc.contains(QStringLiteral("-U lfuse:w:")) || lc.contains(QStringLiteral("-U fuse:w:")));
        }

        // 3. Flash write (+verify) using the same command as the "Program" button
        const QString fw = firmwarePath();
        if (fw.isEmpty())
            QSKIP("Set AVRPROGQT_HW_FIRMWARE to a .hex file for the flash write test");
        QVERIFY2(QFileInfo::exists(fw), qPrintable(QStringLiteral("firmware not found: ") + fw));
        state.flashFile = fw;
        state.flashFileFormat = QStringLiteral("a");
        state.flashFileOperation = QStringLiteral("w");
        err = runMemoryBlocking(runner, CmdLine::generate(state), &code);
        QVERIFY2(code == 0, qPrintable(err));
        QVERIFY2(isBenignUsbaspWarning(err), qPrintable(err));
        QVERIFY2(err.contains(QStringLiteral("Writing")), qPrintable(err));
        QVERIFY2(err.contains(QStringLiteral("verified")), qPrintable(err));

        // 4. Explicit verify
        state.flashFileOperation = QStringLiteral("v");
        err = runMemoryBlocking(runner, CmdLine::generateFlash(state), &code);
        QVERIFY2(code == 0, qPrintable(err));
        QVERIFY2(isBenignUsbaspWarning(err), qPrintable(err));

        // 5. Read flash back (format "a" is rewritten to Intel HEX "i")
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString readBack = tmp.filePath(QStringLiteral("readback.hex"));
        state.flashFile = readBack;
        state.flashFileOperation = QStringLiteral("r");
        state.flashFileFormat = QStringLiteral("a");
        const CmdLine::Generated readGen = CmdLine::generateFlash(state);
        QVERIFY(readGen.display.contains(QStringLiteral("\":i ")));
        err = runMemoryBlocking(runner, readGen, &code);
        QVERIFY2(code == 0, qPrintable(err));
        QVERIFY2(QFileInfo::exists(readBack), "read-back file was not created");
        QVERIFY(QFileInfo(readBack).size() > 0);
        qInfo() << "Read back" << QFileInfo(readBack).size() << "bytes of flash to" << readBack;

        // 6. Read EEPROM as raw binary (.eep)
        const QString readEeprom = tmp.filePath(QStringLiteral("readback.eep"));
        state.eepromFile = readEeprom;
        state.eepromFileFormat = QStringLiteral("a");
        state.eepromFileOperation = QStringLiteral("r");
        const CmdLine::Generated eepGen = CmdLine::generateEEPROM(state);
        QVERIFY2(eepGen.display.contains(QStringLiteral("\":r ")), qPrintable(eepGen.display));
        err = runMemoryBlocking(runner, eepGen, &code);
        QVERIFY2(code == 0, qPrintable(err));
        QVERIFY2(QFileInfo::exists(readEeprom), "EEPROM read-back file was not created");
        QCOMPARE(QFileInfo(readEeprom).size(), qint64(64)); // ATtiny13 EEPROM = 64 bytes
        qInfo() << "Read back" << QFileInfo(readEeprom).size() << "bytes of EEPROM (raw)";
    }

    void guiWorkflowOnHardware()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        qputenv("AVRPROGQT_CONFIG_DIR", tmp.path().toUtf8());
        qunsetenv("AVRPROGQT_PORTABLE");

        testutil::LogCollector lc;
        Settings settings(tmp.filePath(QStringLiteral("AvrProgQT.conf")));
        settings.setLanguage(QStringLiteral("english"));
        settings.setAvrSizeLoc(QString()); // system avr-size
        settings.sync();

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        const QString sum = w.summary();
        QVERIFY2(sum.contains(QStringLiteral("version=8.3")), qPrintable(sum));
        QVERIFY2(sum.contains(QStringLiteral("programmers=184")), qPrintable(sum));
        QVERIFY2(sum.contains(QStringLiteral("mcus=392")), qPrintable(sum));

        auto *cmbProg = w.findChild<QComboBox *>(QStringLiteral("cmbProg"));
        auto *cmbMcu = w.findChild<QComboBox *>(QStringLiteral("cmbMcu"));
        auto *lblSig = w.findChild<QLabel *>(QStringLiteral("lblSig"));
        auto *txtHFuse = w.findChild<QLineEdit *>(QStringLiteral("txtHFuse"));
        auto *txtLFuse = w.findChild<QLineEdit *>(QStringLiteral("txtLFuse"));
        auto *txtLock = w.findChild<QLineEdit *>(QStringLiteral("txtLock"));
        QVERIFY(cmbProg && cmbMcu && lblSig && txtHFuse && txtLFuse && txtLock);

        // Select usbasp and detect MCU on the real device
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        w.findChild<QPushButton *>(QStringLiteral("btnDetect"))->click();
        QTRY_COMPARE_WITH_TIMEOUT(lblSig->text(), QStringLiteral("1E9007"), 60000);
        QCOMPARE(cmbMcu->currentData().toString(), QStringLiteral("t13"));
        qInfo() << "GUI detect:" << lc.all().right(200);

        // Read fuses and lock bits
        w.findChild<QPushButton *>(QStringLiteral("btnReadFuses"))->click();
        QTRY_VERIFY_WITH_TIMEOUT(txtHFuse->text().startsWith(QStringLiteral("0x")), 60000);
        QTRY_VERIFY_WITH_TIMEOUT(txtLFuse->text().startsWith(QStringLiteral("0x")), 60000);
        w.findChild<QPushButton *>(QStringLiteral("btnReadLock"))->click();
        QTRY_VERIFY_WITH_TIMEOUT(txtLock->text().startsWith(QStringLiteral("0x")), 60000);
        qInfo() << "GUI fuses:" << txtHFuse->text() << txtLFuse->text() << "lock:" << txtLock->text();

        // Flash write + verify through the main "Program!" button
        const QString fw = firmwarePath();
        if (fw.isEmpty())
            QSKIP("Set AVRPROGQT_HW_FIRMWARE to a .hex file for the flash write test");
        QVERIFY2(QFileInfo::exists(fw), qPrintable(QStringLiteral("firmware not found: ") + fw));
        w.findChild<QLineEdit *>(QStringLiteral("txtFlashFile"))->setText(fw);
        QVERIFY(lc.contains(QStringLiteral("Bytes")));
        const int before = lc.all().size();
        w.findChild<QPushButton *>(QStringLiteral("btnProgram"))->click();
        QTRY_VERIFY_WITH_TIMEOUT(
            lc.all().mid(before).contains(QStringLiteral("Avrdude done.  Thank you.")), 90000);
        const QString tail = lc.all().mid(before);
        QVERIFY2(tail.contains(QStringLiteral("Writing")), qPrintable(tail));
        QVERIFY2(tail.contains(QStringLiteral("bytes of flash verified")), qPrintable(tail));
        QVERIFY2(!tail.contains(QStringLiteral("error:")), qPrintable(tail));

        w.close();
        qunsetenv("AVRPROGQT_CONFIG_DIR");
    }
};

QTEST_MAIN(TestHw)
#include "test_hw.moc"
