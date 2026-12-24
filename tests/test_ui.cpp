// AvrProgQT - UI tests (MainWindow + dialogs, run with QT_QPA_PLATFORM=offscreen)
#include "core/AvrdudeConf.h"
#include "core/Fuses.h"
#include "core/Settings.h"
#include "testutil.h"
#include "ui/AboutDialog.h"
#include "ui/EnterTextDialog.h"
#include "ui/FuseSelectorDialog.h"
#include "ui/MainWindow.h"
#include "ui/OptionsDialog.h"
#include "ui/PresetManagerDialog.h"

#include <QCheckBox>
#include <QAbstractButton>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QStatusBar>
#include <QStyle>
#include <QStyleOptionComboBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

using namespace avrprogqt;

class TestUi : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir *m_tmp = nullptr;

    static QString fakeAvrdude() { return testutil::testsDir() + QStringLiteral("/scripts/fake-avrdude"); }
    static QString fakeAvrSize() { return testutil::testsDir() + QStringLiteral("/scripts/fake-avr-size"); }
    static QString testConf() { return testutil::testsDir() + QStringLiteral("/data/avrdude.conf"); }

    void configure(Settings &s)
    {
        s.setAvrdudeLoc(fakeAvrdude());
        s.setAvrdudeConfLoc(testConf());
        s.setAvrSizeLoc(fakeAvrSize());
        s.setLanguage(QStringLiteral("english"));
        s.sync();
    }

    template<typename T>
    static T *child(QWidget &w, const char *name)
    {
        T *c = w.findChild<T *>(QString::fromLatin1(name));
        return c;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(testutil::loadEnglish());
        qputenv("AVRPROGQT_DATA_DIR", testutil::dataDir().toUtf8());
    }

    void cleanupTestCase() { qunsetenv("AVRPROGQT_DATA_DIR"); }

    void init()
    {
        m_tmp = new QTemporaryDir();
        QVERIFY(m_tmp->isValid());
        qputenv("AVRPROGQT_CONFIG_DIR", m_tmp->path().toUtf8());
        qunsetenv("AVRPROGQT_PORTABLE");
    }

    void cleanup()
    {
        delete m_tmp;
        m_tmp = nullptr;
        qunsetenv("AVRPROGQT_CONFIG_DIR");
    }

    void startupSummary()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        const QString sum = w.summary();
        QVERIFY2(sum.contains(QStringLiteral("version=8.3")), qPrintable(sum));
        QVERIFY2(sum.contains(QStringLiteral("programmers=184")), qPrintable(sum));
        QVERIFY2(sum.contains(QStringLiteral("mcus=392")), qPrintable(sum));
        QVERIFY2(lc.contains(QStringLiteral("Loaded 184 programmers and 392 MCUs")), qPrintable(lc.all()));

        auto *cmbPresets = child<QComboBox>(w, "cmbPresets");
        QVERIFY(cmbPresets);
        QCOMPARE(cmbPresets->count(), 10);
        QCOMPARE(cmbPresets->currentText(), QStringLiteral("Default"));

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        QVERIFY(cmbProg && cmbMcu);
        // 184 active programmers + 1 placeholder; more than 392 MCUs + placeholder
        QVERIFY(cmbProg->count() > 150);
        QVERIFY(cmbMcu->count() > 380);

        auto *btnProgram = child<QPushButton>(w, "btnProgram");
        auto *btnDetect = child<QPushButton>(w, "btnDetect");
        QVERIFY(!btnProgram->isEnabled());
        QVERIFY(!btnDetect->isEnabled());
        // The fuse summary window is not shown until fuses are read/written.
        QVERIFY(w.findChild<QDialog *>(QStringLiteral("fuseSummaryDialog")) == nullptr);
        QVERIFY(child<QPushButton>(w, "btnFuseInfo"));

        // The window has a fixed size, so groups never get compressed.
        QCOMPARE(w.minimumSize(), w.maximumSize());
        QVERIFY(w.width() >= 1000);
        QVERIFY(w.height() >= 780);

        // Detect button lives in the MCU group (next to the MCU combo).
        QCOMPARE(btnDetect->parentWidget()->objectName(), QStringLiteral("gbMcu"));
        QCOMPARE(cmbMcu->parentWidget()->objectName(), QStringLiteral("gbMcu"));

        // Programmer/MCU combos use a scrollable popup (read-only editable combo,
        // otherwise Fusion style uses a menu-like popup without a scrollbar).
        QVERIFY(cmbProg->isEditable());
        QVERIFY(cmbProg->lineEdit()->isReadOnly());
        QVERIFY(cmbMcu->isEditable());
        QVERIFY(cmbMcu->lineEdit()->isReadOnly());
        QVERIFY(cmbProg->maxVisibleItems() >= 10);
        // The Fusion style uses a menu-like popup (no scrollbar) unless the combo
        // is editable; SH_ComboBox_Popup must be 0 for the scrollable list popup.
        for (QComboBox *combo : {cmbProg, cmbMcu}) {
            QStyleOptionComboBox opt;
            opt.editable = combo->isEditable();
            QCOMPARE(combo->style()->styleHint(QStyle::SH_ComboBox_Popup, &opt, combo), 0);
        }

        // Layout alignment: Programmer has the same width as Flash and EEPROM,
        // the Fuses & lock bits bottom edge matches the EEPROM bottom edge.
        auto *gbProgrammer = child<QGroupBox>(w, "gbProgrammer");
        auto *gbFlash = child<QGroupBox>(w, "gbFlash");
        auto *gbEeprom = child<QGroupBox>(w, "gbEeprom");
        auto *gbFuseLock = child<QGroupBox>(w, "gbFuseLock");
        auto *gbOptions = child<QGroupBox>(w, "gbOptions");
        QVERIFY(gbProgrammer && gbFlash && gbEeprom && gbFuseLock && gbOptions);
        QCOMPARE(gbProgrammer->width(), gbFlash->width());
        QCOMPARE(gbFlash->width(), gbEeprom->width());
        QCOMPARE(gbFuseLock->geometry().bottom(), gbEeprom->geometry().bottom());
        QCOMPARE(gbFuseLock->geometry().top(), gbFlash->geometry().top());
        QCOMPARE(gbOptions->width(), gbFlash->width());

        // Groups are never compressed below their size hint.
        QCOMPARE(gbFuseLock->sizePolicy().horizontalPolicy(), QSizePolicy::Fixed);
        QCOMPARE(gbFuseLock->sizePolicy().verticalPolicy(), QSizePolicy::Expanding);
        QCOMPARE(gbOptions->sizePolicy().horizontalPolicy(), QSizePolicy::Preferred);
        QCOMPARE(gbOptions->sizePolicy().verticalPolicy(), QSizePolicy::Fixed);
        QVERIFY(gbFuseLock->width() >= gbFuseLock->sizeHint().width());
        QVERIFY(gbFuseLock->height() >= gbFuseLock->sizeHint().height());
        QVERIFY(gbOptions->width() >= gbOptions->sizeHint().width());
        QVERIFY(gbOptions->height() >= gbOptions->sizeHint().height());
    }

    void hoveringFileFieldsDoesNotResizeConsole()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();
        QTest::qWait(50);

        auto *console = child<QPlainTextEdit>(w, "console");
        QVERIFY(console);
        const QSize consoleSize = console->size();
        const int statusHeight = w.statusBar()->height();
        const int progressY = console->y();

        for (const char *name : {"txtFlashFile", "txtEepromFile"}) {
            auto *edit = child<QLineEdit>(w, name);
            QVERIFY(edit);
            QEvent enter(QEvent::Enter);
            QCoreApplication::sendEvent(edit, &enter);
            QTest::qWait(30);
            QCOMPARE(console->size(), consoleSize);
            QCOMPARE(w.statusBar()->height(), statusHeight);
            QCOMPARE(console->y(), progressY);
            QEvent leave(QEvent::Leave);
            QCoreApplication::sendEvent(edit, &leave);
            QTest::qWait(30);
            QCOMPARE(console->size(), consoleSize);
            QCOMPARE(w.statusBar()->height(), statusHeight);
        }
    }

    void externalAvrdudeLocationIsUsed()
    {
        // Selecting a custom (external) avrdude binary in Options makes the app use it
        // instead of the auto-detected / bundled one.
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);
        settings.setAvrdudeLoc(fakeAvrdude());
        settings.sync();

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        const QString sum = w.summary();
        QVERIFY2(sum.contains(QStringLiteral("version=8.3")), qPrintable(sum));
        QVERIFY2(sum.contains(QStringLiteral("binary=") + fakeAvrdude()), qPrintable(sum));
        QVERIFY2(sum.contains(QStringLiteral("programmers=184")), qPrintable(sum));

        // A non-existent external path automatically falls back to the auto-detected
        // (bundled in AppImage) avrdude and the broken setting is cleared.
        Settings broken(m_tmp->filePath(QStringLiteral("broken.conf")));
        broken.setAvrdudeLoc(QStringLiteral("/nonexistent/avrdude"));
        broken.setAvrdudeConfLoc(testConf());
        broken.setLanguage(QStringLiteral("english"));
        broken.sync();
        testutil::LogCollector lc2;
        MainWindow w2(lc2.log, broken, QString());
        w2.show();
        w2.startup();
        QVERIFY2(lc2.contains(QStringLiteral("Cannot use '/nonexistent/avrdude'")), qPrintable(lc2.all()));
        QVERIFY(broken.avrdudeLoc().isEmpty());
        QVERIFY2(!w2.summary().contains(QStringLiteral("binary=/nonexistent/avrdude")), qPrintable(w2.summary()));

        // An executable that is not avrdude (no version line) also falls back.
        const QString bogus = m_tmp->filePath(QStringLiteral("not-avrdude"));
        QFile bf(bogus);
        QVERIFY(bf.open(QIODevice::WriteOnly));
        bf.write("#!/bin/sh\necho 'hello, I am not avrdude' >&2\nexit 0\n");
        bf.close();
        QVERIFY(QFile::setPermissions(bogus, QFile::permissions(bogus) | QFileDevice::ExeOwner
                                                              | QFileDevice::ExeGroup | QFileDevice::ExeOther));
        Settings weird(m_tmp->filePath(QStringLiteral("weird.conf")));
        weird.setAvrdudeLoc(bogus);
        weird.setAvrdudeConfLoc(testConf());
        weird.setLanguage(QStringLiteral("english"));
        weird.sync();
        testutil::LogCollector lc3;
        MainWindow w3(lc3.log, weird, QString());
        w3.show();
        w3.startup();
        QVERIFY2(lc3.contains(QStringLiteral("Cannot use '") + bogus), qPrintable(lc3.all()));
        QVERIFY(weird.avrdudeLoc().isEmpty());
        QVERIFY2(!w3.summary().contains(QStringLiteral("binary=") + bogus), qPrintable(w3.summary()));
    }

    void wrongConfPathFallsBackToAutoDetection()
    {
        // Ensure an auto-detectable avrdude.conf exists in the current working directory
        // (one of the resolver's auto-detection candidates).
        const QString autoConf = QDir::currentPath() + QStringLiteral("/avrdude.conf");
        const bool haveConf = QFile::exists(autoConf)
            || QFile::exists(QStringLiteral("/etc/avrdude.conf"))
            || QFile::exists(QStringLiteral("/usr/local/etc/avrdude.conf"));
        if (!haveConf)
            QVERIFY(QFile::copy(testConf(), autoConf));

        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("badconf.conf")));
        settings.setAvrdudeLoc(fakeAvrdude());
        settings.setAvrdudeConfLoc(QStringLiteral("/nonexistent/avrdude.conf"));
        settings.setAvrSizeLoc(fakeAvrSize());
        settings.setLanguage(QStringLiteral("english"));
        settings.sync();

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        QVERIFY2(lc.contains(QStringLiteral("Cannot use '/nonexistent/avrdude.conf'")),
                 qPrintable(lc.all()));
        QVERIFY(settings.avrdudeConfLoc().isEmpty());
        QVERIFY2(!w.summary().contains(QStringLiteral("programmers=0")), qPrintable(w.summary()));
        QVERIFY(!lc.contains(QStringLiteral("Loaded 0 programmers")));
    }

    void presetLoadAndCommandLine()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbPresets = child<QComboBox>(w, "cmbPresets");
        const int idx = cmbPresets->findText(QStringLiteral("ATmega328P barebones (16MHz)"));
        QVERIFY(idx >= 0);
        cmbPresets->setCurrentIndex(idx);

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        QCOMPARE(cmbProg->currentData().toString(), QStringLiteral("usbasp"));
        QCOMPARE(cmbMcu->currentData().toString(), QStringLiteral("m328p"));
        QCOMPARE(child<QLineEdit>(w, "txtCmdLine")->text(), QStringLiteral("-c usbasp -p m328p "));
        QCOMPARE(child<QLabel>(w, "lblFlashSize")->text(), QStringLiteral("32 KB"));
        QCOMPARE(child<QLabel>(w, "lblEepromSize")->text(), QStringLiteral("1 KB"));
        QCOMPARE(child<QLabel>(w, "lblSig")->text(), QStringLiteral("1E950F"));
        QVERIFY(child<QPushButton>(w, "btnProgram")->isEnabled());
        QVERIFY(child<QPushButton>(w, "btnDetect")->isEnabled());
    }

    void manualSelectionAndReadFormatFix()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        auto *txtCmd = child<QLineEdit>(w, "txtCmdLine");

        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("arduino")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));
        QCOMPARE(txtCmd->text(), QStringLiteral("-c arduino -p t13 "));
        QCOMPARE(child<QLabel>(w, "lblSig")->text(), QStringLiteral("1E9007"));

        child<QRadioButton>(w, "rbFlashRead")->setChecked(true);
        child<QLineEdit>(w, "txtFlashFile")->setText(QStringLiteral("/tmp/firmware 1.hex"));
        auto *cmbFormat = child<QComboBox>(w, "cmbFlashFormat");
        QCOMPARE(cmbFormat->currentData().toString(), QStringLiteral("a"));
        QCOMPARE(txtCmd->text(),
                 QStringLiteral("-c arduino -p t13 -U flash:r:\"/tmp/firmware 1.hex\":i "));

        child<QCheckBox>(w, "cbForce")->setChecked(true);
        child<QCheckBox>(w, "cbNoVerify")->setChecked(true);
        QCOMPARE(txtCmd->text(),
                 QStringLiteral("-c arduino -p t13 -F -V -U flash:r:\"/tmp/firmware 1.hex\":i "));
    }

    void usbaspBitClockStack()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        auto *txtBitClock = child<QLineEdit>(w, "txtBitClock");
        auto *cmbFreq = child<QComboBox>(w, "cmbUsbAspFreq");
        auto *txtCmd = child<QLineEdit>(w, "txtCmdLine");

        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));
        QVERIFY(txtBitClock->isHidden());
        QVERIFY(!cmbFreq->isHidden());
        QCOMPARE(cmbFreq->count(), 13);

        cmbFreq->setCurrentIndex(3); // 375 KHz (2.66)
        QCOMPARE(txtBitClock->text(), QStringLiteral("2.66"));
        QVERIFY2(txtCmd->text().contains(QStringLiteral("-B 2.66")), qPrintable(txtCmd->text()));

        // Switching to a non-usbasp programmer restores the normal text box
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("arduino")));
        QVERIFY(!txtBitClock->isHidden());
        QVERIFY(cmbFreq->isHidden());
        QCOMPARE(txtBitClock->text(), QString());
        QVERIFY(!txtCmd->text().contains(QStringLiteral("-B")));
    }

    void detectMcuWithFakeAvrdude()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));

        child<QPushButton>(w, "btnDetect")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("Detected 1e9007")), 8000);
        QCOMPARE(cmbMcu->currentData().toString(), QStringLiteral("t13"));
        QCOMPARE(child<QLabel>(w, "lblSig")->text(), QStringLiteral("1E9007"));
    }

    void readFusesAndLockWithFakeAvrdude()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("m328p")));

        child<QPushButton>(w, "btnReadFuses")->click();
        QTRY_COMPARE_WITH_TIMEOUT(child<QLineEdit>(w, "txtHFuse")->text(), QStringLiteral("0xFF"), 8000);
        QCOMPARE(child<QLineEdit>(w, "txtLFuse")->text(), QStringLiteral("0x6A"));
        QCOMPARE(child<QLineEdit>(w, "txtEFuse")->text(), QStringLiteral("0xFE"));
        QVERIFY2(lc.contains(QStringLiteral("Reading fuses...")), qPrintable(lc.all()));
        QVERIFY2(lc.contains(QStringLiteral("SUCCESS: Read high fuse")), qPrintable(lc.all()));

        child<QPushButton>(w, "btnReadLock")->click();
        QTRY_COMPARE_WITH_TIMEOUT(child<QLineEdit>(w, "txtLock")->text(), QStringLiteral("0x3F"), 8000);
        QVERIFY(lc.contains(QStringLiteral("SUCCESS: Read lock bits")));

        // Reading fuses must NOT open the summary window automatically.
        QVERIFY(w.findChild<QDialog *>(QStringLiteral("fuseSummaryDialog")) == nullptr);

        // The summary window is opened only by the "Info" button in the fuses block.
        child<QPushButton>(w, "btnFuseInfo")->click();
        auto *summary = w.findChild<QDialog *>(QStringLiteral("fuseSummaryDialog"));
        QVERIFY(summary);
        QVERIFY(summary->isVisible());
        auto *summaryText = summary->findChild<QPlainTextEdit *>(QStringLiteral("fuseSummaryText"));
        QVERIFY(summaryText);
        const QString decoded = summaryText->toPlainText();
        QVERIFY2(decoded.contains(QStringLiteral("ATmega328P")), qPrintable(decoded));
        QVERIFY2(decoded.contains(QStringLiteral("LFUSE=0x6A")) || decoded.contains(QStringLiteral("LFUSE=0x6a")),
                 qPrintable(decoded));
        QVERIFY2(decoded.contains(QStringLiteral("LOCK=0x3F")), qPrintable(decoded));
        QVERIFY2(decoded.contains(QStringLiteral("Источник: ")) || decoded.contains(QStringLiteral("Source: ")),
                 qPrintable(decoded));
        QVERIFY(summary->windowTitle().startsWith(QStringLiteral("Fuse settings")));

        // Closing and re-opening via the button updates the content.
        summary->hide();
        QVERIFY(!summary->isVisible());
        child<QLineEdit>(w, "txtHFuse")->setText(QStringLiteral("0xFB"));
        child<QPushButton>(w, "btnFuseInfo")->click();
        QVERIFY(summary->isVisible());
        QVERIFY2(summaryText->toPlainText().contains(QStringLiteral("HFUSE=0xFB")),
                 qPrintable(summaryText->toPlainText()));

        // Writing fuses must NOT open the summary window either.
        summary->hide();
        lc.clear();
        auto clickModalButton = [](int delayMs, const QString &buttonText) {
            QTimer::singleShot(delayMs, [buttonText]() {
                auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                if (!box)
                    return;
                for (QAbstractButton *b : box->buttons()) {
                    if (b->text() == buttonText) {
                        b->click();
                        return;
                    }
                }
                box->reject();
            });
        };
        clickModalButton(150, QStringLiteral("Yes"));
        child<QPushButton>(w, "btnWriteFuses")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QTest::qWait(200);
        QVERIFY2(!summary->isVisible(), "summary window must stay closed after writing fuses");
    }

    void criticalFusesRequireConfirmation()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));

        QString dialogText;
        auto clickModalButton = [&dialogText](int delayMs, const QString &buttonText) {
            QTimer::singleShot(delayMs, [&dialogText, buttonText]() {
                auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                if (!box)
                    return;
                dialogText = box->text();
                for (QAbstractButton *b : box->buttons()) {
                    if (b->text() == buttonText) {
                        b->click();
                        return;
                    }
                }
                box->reject();
            });
        };

        // Non-critical fuse (0xFB: only BODLEVEL1 is programmed) writes without a dialog.
        child<QLineEdit>(w, "txtHFuse")->setText(QStringLiteral("0xFB"));
        child<QPushButton>(w, "btnWriteFuses")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QTest::qWait(200);

        // Critical fuse: RSTDISBL programmed (bit0 = 0 -> 0xFE) -> dialog, Cancel aborts.
        lc.clear();
        child<QLineEdit>(w, "txtHFuse")->setText(QStringLiteral("0xFE"));
        clickModalButton(150, QStringLiteral("Cancel"));
        child<QPushButton>(w, "btnWriteFuses")->click();
        QVERIFY2(dialogText.contains(QStringLiteral("RSTDISBL")), qPrintable(dialogText));
        QVERIFY2(dialogText.contains(QStringLiteral("RESET")), qPrintable(dialogText));
        QTest::qWait(150);
        QVERIFY2(!lc.contains(QStringLiteral("fake-avrdude args:")), qPrintable(lc.all()));

        // Same critical fuse, "Yes" -> the command runs.
        lc.clear();
        clickModalButton(150, QStringLiteral("Yes"));
        child<QPushButton>(w, "btnWriteFuses")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QVERIFY2(lc.contains(QStringLiteral("-U hfuse:w:0xFE:m")), qPrintable(lc.all()));
        QTest::qWait(200);

        // Critical lock bits (LB1 programmed: 0xFE) -> dialog on "Write lock".
        lc.clear();
        dialogText.clear();
        child<QLineEdit>(w, "txtLock")->setText(QStringLiteral("0xFE"));
        clickModalButton(150, QStringLiteral("Cancel"));
        child<QPushButton>(w, "btnWriteLock")->click();
        QVERIFY2(dialogText.contains(QStringLiteral("LB1/LB2")), qPrintable(dialogText));
        QTest::qWait(150);
        QVERIFY(!lc.contains(QStringLiteral("fake-avrdude args:")));

        // "Program!" with "Set fuses" checked and a critical fuse -> dialog too.
        lc.clear();
        dialogText.clear();
        child<QCheckBox>(w, "cbSetFuses")->setChecked(true);
        clickModalButton(150, QStringLiteral("Cancel"));
        child<QPushButton>(w, "btnProgram")->click();
        QVERIFY2(dialogText.contains(QStringLiteral("RSTDISBL")), qPrintable(dialogText));
        QTest::qWait(150);
        QVERIFY(!lc.contains(QStringLiteral("fake-avrdude args:")));
    }

    void programStreamsOutput()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));

        const QString fw = m_tmp->filePath(QStringLiteral("firmware.hex"));
        QFile f(fw);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(":00000001FF\n");
        f.close();

        child<QLineEdit>(w, "txtFlashFile")->setText(fw);
        QVERIFY2(lc.contains(QStringLiteral("firmware.hex: 716 / 1,024 Bytes")), qPrintable(lc.all()));
        QCOMPARE(child<QLineEdit>(w, "txtCmdLine")->text(),
                 QStringLiteral("-c usbasp -p t13 -U flash:w:\"%1\":i ").arg(fw));

        child<QPushButton>(w, "btnProgram")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QVERIFY2(lc.contains(QStringLiteral("-U flash:w:")), qPrintable(lc.all()));
        QVERIFY(lc.contains(QStringLiteral(">>>: fake-avrdude -C ")));
        QTRY_VERIFY_WITH_TIMEOUT(!lc.contains(QStringLiteral("AVRDUDE is running")), 5000);
    }

    void settingsSavedOnClose()
    {
        const QString confPath = m_tmp->filePath(QStringLiteral("AvrProgQT.conf"));
        {
            testutil::LogCollector lc;
            Settings settings(confPath);
            configure(settings);

            MainWindow w(lc.log, settings, QString());
            w.show();
            w.startup();

            auto *cmbPresets = child<QComboBox>(w, "cmbPresets");
            cmbPresets->setCurrentIndex(
                cmbPresets->findText(QStringLiteral("ATmega328P barebones (16MHz)")));
            w.close();
        }

        Settings saved(confPath);
        const PresetData p = saved.previousSettings();
        QCOMPARE(p.programmer, QStringLiteral("usbasp"));
        QCOMPARE(p.mcu, QStringLiteral("m328p"));
        QCOMPARE(p.lfuse, QStringLiteral("0xFF"));
        QCOMPARE(p.flashFormat, QStringLiteral("a"));
        QVERIFY(saved.hasWindowRect());
        QVERIFY(saved.windowRect().width() >= 820);
    }

    void presetArgumentLoadsPreset()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QStringLiteral("ATmega328P barebones (16MHz)"));
        w.show();
        w.startup();

        QCOMPARE(child<QComboBox>(w, "cmbProg")->currentData().toString(), QStringLiteral("usbasp"));
        QCOMPARE(child<QComboBox>(w, "cmbMcu")->currentData().toString(), QStringLiteral("m328p"));
    }

    void unknownPresetArgumentFallsBackToDefault()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QStringLiteral("No such preset"));
        w.show();
        w.startup();

        QCOMPARE(child<QComboBox>(w, "cmbPresets")->currentText(), QStringLiteral("Default"));
    }

    void optionsDialogMapsValues()
    {
        testutil::LogCollector lc;
        AvrdudeConf conf;
        conf.load(testConf(), lc.log);
        QList<const Programmer *> progs;
        for (const auto &p : conf.programmers())
            progs << p.get();
        QList<const MCU *> mcus;
        for (const auto &m : conf.mcus())
            mcus << m.get();

        OptionsDialog::Data initial;
        initial.toolTips = false;
        initial.usePreviousSettings = false;
        initial.avrdudeLocation = QStringLiteral("/x/avrdude");
        initial.avrdudeConfLocation = QStringLiteral("/x/avrdude.conf");
        initial.avrSizeLocation = QStringLiteral("/x/avr-size");
        initial.language = QStringLiteral("russian");
        initial.hiddenProgrammers = {QStringLiteral("usbasp")};
        initial.hiddenMCUs = {QStringLiteral("m328p"), QStringLiteral("t13")};

        OptionsDialog dlg(nullptr, progs, mcus, initial);
        const OptionsDialog::Data r = dlg.result();
        QVERIFY(!r.toolTips);
        QVERIFY(!r.usePreviousSettings);
        QCOMPARE(r.avrdudeLocation, initial.avrdudeLocation);
        QCOMPARE(r.avrdudeConfLocation, initial.avrdudeConfLocation);
        QCOMPARE(r.avrSizeLocation, initial.avrSizeLocation);
        QCOMPARE(r.language, QStringLiteral("russian"));
        QCOMPARE(r.hiddenProgrammers, initial.hiddenProgrammers);
        QCOMPARE(r.hiddenMCUs, initial.hiddenMCUs);
    }

    void optionsDialogClearPathsAndAdjacentConf()
    {
        // Adjacent avrdude.conf detection: <dir>/avrdude.conf, ../etc/avrdude.conf,
        // ../share/avrdude/avrdude.conf and /etc/avrdude.conf for system binaries.
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QDir root(dir.path());
        QVERIFY(root.mkpath(QStringLiteral("bin")));
        QVERIFY(root.mkpath(QStringLiteral("etc")));
        QFile bin(root.filePath(QStringLiteral("bin/avrdude")));
        QVERIFY(bin.open(QIODevice::WriteOnly));
        bin.write("#!/bin/sh\n");
        bin.close();
        QCOMPARE(OptionsDialog::findAdjacentConf(root.filePath(QStringLiteral("bin/avrdude"))), QString());

        QFile conf(root.filePath(QStringLiteral("etc/avrdude.conf")));
        QVERIFY(conf.open(QIODevice::WriteOnly));
        conf.write("# conf\n");
        conf.close();
        QCOMPARE(OptionsDialog::findAdjacentConf(root.filePath(QStringLiteral("bin/avrdude"))),
                 root.filePath(QStringLiteral("etc/avrdude.conf")));

        // Flat layout: <dir>/avrdude.conf wins over ../etc
        QVERIFY(root.mkpath(QStringLiteral("flat")));
        QFile flatBin(root.filePath(QStringLiteral("flat/avrdude")));
        QVERIFY(flatBin.open(QIODevice::WriteOnly));
        flatBin.close();
        QFile flatConf(root.filePath(QStringLiteral("flat/avrdude.conf")));
        QVERIFY(flatConf.open(QIODevice::WriteOnly));
        flatConf.close();
        QCOMPARE(OptionsDialog::findAdjacentConf(root.filePath(QStringLiteral("flat/avrdude"))),
                 root.filePath(QStringLiteral("flat/avrdude.conf")));

        QVERIFY(OptionsDialog::findAdjacentConf(QString()).isEmpty());
        QVERIFY(OptionsDialog::findAdjacentConf(QStringLiteral("/nonexistent/avrdude")).isEmpty());

        // Clear paths button resets all three location fields
        OptionsDialog::Data initial;
        initial.avrdudeLocation = QStringLiteral("/x/avrdude");
        initial.avrdudeConfLocation = QStringLiteral("/x/avrdude.conf");
        initial.avrSizeLocation = QStringLiteral("/x/avr-size");
        initial.language = QStringLiteral("english");
        OptionsDialog dlg(nullptr, {}, {}, initial);
        auto *clearBtn = dlg.findChild<QPushButton *>(QStringLiteral("btnClearPaths"));
        QVERIFY(clearBtn);
        clearBtn->click();
        const OptionsDialog::Data cleared = dlg.result();
        QVERIFY(cleared.avrdudeLocation.isEmpty());
        QVERIFY(cleared.avrdudeConfLocation.isEmpty());
        QVERIFY(cleared.avrSizeLocation.isEmpty());
        QCOMPARE(cleared.language, QStringLiteral("english"));
    }

    void smallDialogs()
    {
        EnterTextDialog enter(nullptr, QStringLiteral("_NEWPRESETNAME"), QStringLiteral("prefill"));
        QCOMPARE(enter.windowTitle(), QStringLiteral("New preset name"));
        QCOMPARE(enter.inputText(), QStringLiteral("prefill"));

        AboutDialog about;
        QCOMPARE(about.windowTitle(), QStringLiteral("About"));
        bool hasAuthor = false;
        for (const QLabel *label : about.findChildren<QLabel *>()) {
            if (label->text().contains(QStringLiteral("serj58penza")))
                hasAuthor = true;
        }
        QVERIFY2(hasAuthor, "About dialog must mention the author serj58penza");
    }

    void fuseSelectorDialogValues()
    {
        FusesList fuses;
        QVERIFY(fuses.load(testutil::dataDir() + QStringLiteral("/bits.xml")));
        MCU mcu(QStringLiteral("t13"), QStringLiteral("ATtiny13"), true, QStringLiteral("1e9007"),
                true, 1024, 64, nullptr, {});

        FuseSelectorDialog dlg(nullptr, mcu, fuses,
                               {QStringLiteral("6a"), QStringLiteral("ff"), QStringLiteral("fb"),
                                QStringLiteral("3f")});
        QCOMPARE(dlg.newFuses(), QStringList({QStringLiteral("6A"), QStringLiteral("FF"),
                                              QStringLiteral("FB"), QStringLiteral("3F")}));

        // Invalid hex falls back to 0xFF like the original implementation
        FuseSelectorDialog dlg2(nullptr, mcu, fuses,
                                {QStringLiteral("zz"), QString(), QStringLiteral("00"),
                                 QStringLiteral("ff")});
        QCOMPARE(dlg2.newFuses(), QStringList({QStringLiteral("FF"), QStringLiteral("FF"),
                                               QStringLiteral("00"), QStringLiteral("FF")}));

        // Hovering a fuse/lock bit shows its description as a tooltip.
        auto *rstdisbl = dlg.findChild<QPushButton *>(QStringLiteral("fuseBit_HFUSE_0"));
        QVERIFY(rstdisbl);
        QVERIFY2(rstdisbl->toolTip().contains(QStringLiteral("RSTDISBL")),
                 qPrintable(rstdisbl->toolTip()));
        QVERIFY2(rstdisbl->toolTip().contains(QStringLiteral("RESET")),
                 qPrintable(rstdisbl->toolTip()));
        // Tooltip is wrapped and compact: every line fits well inside the window width,
        // no unreadable/replacement characters.
        QVERIFY(rstdisbl->toolTip().contains(QLatin1Char('\n')));
        QVERIFY(!rstdisbl->toolTip().contains(QChar(0xFFFD)));
        const QFontMetrics fm(dlg.font());
        for (const QString &line : rstdisbl->toolTip().split(QLatin1Char('\n')))
            QVERIFY2(fm.horizontalAdvance(line) <= 600, qPrintable(line));
        auto *cksel0 = dlg.findChild<QPushButton *>(QStringLiteral("fuseBit_LFUSE_0"));
        QVERIFY(cksel0);
        QVERIFY2(cksel0->toolTip().contains(QStringLiteral("CKSEL0")), qPrintable(cksel0->toolTip()));
        QVERIFY2(cksel0->toolTip().contains(QStringLiteral("Clock")), qPrintable(cksel0->toolTip()));
        auto *lb1 = dlg.findChild<QPushButton *>(QStringLiteral("fuseBit__LOCKBITS_0"));
        QVERIFY(lb1);
        QVERIFY2(lb1->toolTip().contains(QStringLiteral("LB1")), qPrintable(lb1->toolTip()));
    }

    void languageSwitchAppliesImmediately()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *btnProgram = child<QPushButton>(w, "btnProgram");
        QVERIFY(btnProgram);
        QCOMPARE(btnProgram->text(), QStringLiteral("Program!"));
        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        QCOMPARE(cmbProg->itemText(0), QStringLiteral("Select a programmer..."));

        // Simulate selecting Russian in Options: the whole UI and fuse help switch at once.
        settings.setLanguage(QStringLiteral("russian"));
        w.reloadLanguage();
        QVERIFY2(btnProgram->text() != QStringLiteral("Program!"), qPrintable(btnProgram->text()));
        QVERIFY2(cmbProg->itemText(0) != QStringLiteral("Select a programmer..."),
                 qPrintable(cmbProg->itemText(0)));
        QVERIFY(w.windowTitle().startsWith(QStringLiteral("AvrProgQT 1.1")));
        QVERIFY(lc.contains(QStringLiteral("Loaded 184 programmers and 392 MCUs")));

        // Fuse selector tooltips follow the selected language too.
        FusesList fuses;
        QVERIFY(fuses.load(testutil::dataDir() + QStringLiteral("/bits.xml")));
        MCU mcu(QStringLiteral("t13"), QStringLiteral("ATtiny13"), true, QStringLiteral("1e9007"),
                true, 1024, 64, nullptr, {});
        FuseSelectorDialog dlg(nullptr, mcu, fuses,
                               {QStringLiteral("6a"), QStringLiteral("fb"), QStringLiteral("ff"),
                                QStringLiteral("ff")});
        auto *bit0 = dlg.findChild<QPushButton *>(QStringLiteral("fuseBit_HFUSE_0"));
        QVERIFY(bit0);
        QVERIFY2(bit0->toolTip().contains(QString::fromUtf8("Отключение")),
                 qPrintable(bit0->toolTip()));
        QVERIFY2(bit0->toolTip().contains(QString::fromUtf8("высоковольтным программатором")),
                 qPrintable(bit0->toolTip()));

        // Restore English for the remaining tests.
        settings.setLanguage(QStringLiteral("english"));
        w.reloadLanguage();
        QCOMPARE(btnProgram->text(), QStringLiteral("Program!"));
        QVERIFY(testutil::loadEnglish());
    }

    void fuseSummaryShowsOccupiedMemory()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));

        // Flash file measured by fake avr-size (716 bytes); EEPROM file overflows 64 B.
        const QString fw = m_tmp->filePath(QStringLiteral("firmware.hex"));
        const QString ee = m_tmp->filePath(QStringLiteral("eeprom.eep"));
        {
            QFile f(fw);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(":00000001FF\n");
            f.close();
        }
        {
            // Raw EEPROM file of 716 bytes (overflows the 64-byte ATtiny13 EEPROM).
            QFile f(ee);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(716, '\xFF'));
            f.close();
        }
        child<QLineEdit>(w, "txtFlashFile")->setText(fw);
        child<QLineEdit>(w, "txtEepromFile")->setText(ee);
        QVERIFY2(lc.contains(QStringLiteral("firmware.hex: 716 / 1,024 Bytes")), qPrintable(lc.all()));

        child<QPushButton>(w, "btnFuseInfo")->click();
        auto *summary = w.findChild<QDialog *>(QStringLiteral("fuseSummaryDialog"));
        QVERIFY(summary);
        QVERIFY(summary->isVisible());
        auto *summaryText = summary->findChild<QPlainTextEdit *>(QStringLiteral("fuseSummaryText"));
        QVERIFY(summaryText);
        const QString text = summaryText->toPlainText();
        QVERIFY2(text.contains(QStringLiteral("Flash: 716 / 1024 B (69.92%) — firmware.hex")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("EEPROM: 716 / 64 B (1118.75%)")) && text.contains(QStringLiteral("[!]")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("eeprom.eep")), qPrintable(text));
    }

    void sameReadFileIsBlocked()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));

        // Both blocks read into the same file -> must be refused with an error dialog.
        const QString same = m_tmp->filePath(QStringLiteral("dump.hex"));
        child<QRadioButton>(w, "rbFlashRead")->setChecked(true);
        child<QRadioButton>(w, "rbEepromRead")->setChecked(true);
        child<QLineEdit>(w, "txtFlashFile")->setText(same);
        child<QLineEdit>(w, "txtEepromFile")->setText(same);

        QString dialogText;
        QTimer::singleShot(150, [&dialogText]() {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!box)
                return;
            dialogText = box->text();
            box->accept();
        });
        lc.clear();
        child<QPushButton>(w, "btnProgram")->click();
        QVERIFY2(dialogText.contains(QStringLiteral("dump.hex")), qPrintable(dialogText));
        QVERIFY2(dialogText.contains(QStringLiteral("same file")), qPrintable(dialogText));
        QTest::qWait(150);
        QVERIFY2(!lc.contains(QStringLiteral(">>>: ")), qPrintable(lc.all()));
        QVERIFY2(!lc.contains(QStringLiteral("fake-avrdude args:")), qPrintable(lc.all()));

        // Different file names -> the command runs and reads both memories.
        child<QLineEdit>(w, "txtEepromFile")->setText(m_tmp->filePath(QStringLiteral("eeprom.hex")));
        lc.clear();
        child<QPushButton>(w, "btnProgram")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QVERIFY2(lc.contains(QStringLiteral("flash:r:")), qPrintable(lc.all()));
        QVERIFY2(lc.contains(QStringLiteral("eeprom:r:")), qPrintable(lc.all()));
        QTest::qWait(200);

        // Same file but both write/verify (no read) -> allowed (no data overwrite).
        lc.clear();
        child<QLineEdit>(w, "txtEepromFile")->setText(same);
        child<QRadioButton>(w, "rbFlashWrite")->setChecked(true);
        child<QRadioButton>(w, "rbEepromVerify")->setChecked(true);
        child<QPushButton>(w, "btnWriteLock")->setEnabled(true);
        // Create the source file so the command can actually be issued.
        QFile f(same);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(":00000001FF\n");
        f.close();
        lc.clear();
        child<QPushButton>(w, "btnProgram")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QTest::qWait(200);
    }

    void readFormatsByExtensionInUi()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));
        child<QRadioButton>(w, "rbFlashRead")->setChecked(true);
        child<QRadioButton>(w, "rbEepromRead")->setChecked(true);
        child<QLineEdit>(w, "txtFlashFile")->setText(QStringLiteral("/tmp/flash.hex"));
        child<QLineEdit>(w, "txtEepromFile")->setText(QStringLiteral("/tmp/eeprom.eep"));
        const QString cmd = child<QLineEdit>(w, "txtCmdLine")->text();
        QVERIFY2(cmd.contains(QStringLiteral("-U flash:r:\"/tmp/flash.hex\":i ")), qPrintable(cmd));
        QVERIFY2(cmd.contains(QStringLiteral("-U eeprom:r:\"/tmp/eeprom.eep\":r ")), qPrintable(cmd));
    }

    void sizesRefreshedAfterRead()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));

        // Files do not exist yet (will be created by the fake avrdude read).
        const QString fw = m_tmp->filePath(QStringLiteral("read_flash.hex"));
        const QString ee = m_tmp->filePath(QStringLiteral("read_eeprom.eep"));
        child<QRadioButton>(w, "rbFlashRead")->setChecked(true);
        child<QRadioButton>(w, "rbEepromRead")->setChecked(true);
        child<QLineEdit>(w, "txtFlashFile")->setText(fw);
        child<QLineEdit>(w, "txtEepromFile")->setText(ee);
        QVERIFY(!QFile::exists(fw));
        QVERIFY(!QFile::exists(ee));

        lc.clear();
        child<QPushButton>(w, "btnProgram")->click();
        // After the read finishes the occupied sizes are recalculated and logged.
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("read_flash.hex: 716 / 1,024 Bytes")), 8000);
        QVERIFY2(lc.contains(QStringLiteral("read_eeprom.eep: 64 / 64 Bytes")), qPrintable(lc.all()));
        QVERIFY2(!lc.contains(QStringLiteral("размер не определён")), qPrintable(lc.all()));

        // The summary window shows the sizes of the freshly read files.
        child<QPushButton>(w, "btnFuseInfo")->click();
        auto *summary = w.findChild<QDialog *>(QStringLiteral("fuseSummaryDialog"));
        QVERIFY(summary);
        auto *summaryText = summary->findChild<QPlainTextEdit *>(QStringLiteral("fuseSummaryText"));
        QVERIFY(summaryText);
        const QString text = summaryText->toPlainText();
        QVERIFY2(text.contains(QStringLiteral("Flash: 716 / 1024 B (69.92%) — read_flash.hex")),
                 qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("EEPROM: 64 / 64 B (100.00%) — read_eeprom.eep")),
                 qPrintable(text));
        QVERIFY2(!text.contains(QStringLiteral("размер не определён")), qPrintable(text));
        QTest::qWait(200);
    }

    void formatMismatchAndSizeWarnings()
    {
        testutil::LogCollector lc;
        Settings settings(m_tmp->filePath(QStringLiteral("AvrProgQT.conf")));
        configure(settings);

        MainWindow w(lc.log, settings, QString());
        w.show();
        w.startup();

        auto *cmbProg = child<QComboBox>(w, "cmbProg");
        auto *cmbMcu = child<QComboBox>(w, "cmbMcu");
        cmbProg->setCurrentIndex(cmbProg->findData(QStringLiteral("usbasp")));
        cmbMcu->setCurrentIndex(cmbMcu->findData(QStringLiteral("t13")));

        QString dialogText;
        auto clickModalButton = [&dialogText](int delayMs, const QString &buttonText) {
            QTimer::singleShot(delayMs, [&dialogText, buttonText]() {
                auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                if (!box)
                    return;
                dialogText = box->text();
                for (QAbstractButton *b : box->buttons()) {
                    if (b->text() == buttonText) {
                        b->click();
                        return;
                    }
                }
                box->reject();
            });
        };

        // --- 1. Explicit Intel Hex format with .eep extension -> warning ---
        const QString eep = m_tmp->filePath(QStringLiteral("dump.eep"));
        child<QLineEdit>(w, "txtEepromFile")->setText(eep);
        child<QRadioButton>(w, "rbEepromRead")->setChecked(true);
        auto *cmbEepFormat = child<QComboBox>(w, "cmbEepromFormat");
        cmbEepFormat->setCurrentIndex(cmbEepFormat->findData(QStringLiteral("i")));
        dialogText.clear();
        lc.clear();
        clickModalButton(150, QStringLiteral("Cancel"));
        child<QPushButton>(w, "btnEepromGo")->click();
        QVERIFY2(dialogText.contains(QStringLiteral("Intel Hex")), qPrintable(dialogText));
        QVERIFY2(dialogText.contains(QStringLiteral(".eep")), qPrintable(dialogText));
        QVERIFY2(dialogText.contains(QStringLiteral("Raw binary")), qPrintable(dialogText));
        QTest::qWait(150);
        QVERIFY2(!lc.contains(QStringLiteral("fake-avrdude args:")), qPrintable(lc.all()));

        // "Yes" continues with the explicitly selected format
        dialogText.clear();
        lc.clear();
        clickModalButton(150, QStringLiteral("Yes"));
        child<QPushButton>(w, "btnEepromGo")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QVERIFY2(lc.contains(QStringLiteral("eeprom:r:") + eep + QStringLiteral(":i")), qPrintable(lc.all()));
        QTest::qWait(200);

        // Auto + .eep -> no warning at all (raw binary)
        cmbEepFormat->setCurrentIndex(cmbEepFormat->findData(QStringLiteral("a")));
        dialogText.clear();
        lc.clear();
        child<QPushButton>(w, "btnEepromGo")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QVERIFY2(dialogText.isEmpty(), qPrintable(dialogText));
        QVERIFY2(lc.contains(QStringLiteral("eeprom:r:") + eep + QStringLiteral(":r")), qPrintable(lc.all()));
        QTest::qWait(200);

        // --- 2. Raw binary bigger than MCU Flash -> size warning ---
        const QString big = m_tmp->filePath(QStringLiteral("big.bin"));
        {
            QFile f(big);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(2048, '\xA5'));
        }
        child<QRadioButton>(w, "rbFlashWrite")->setChecked(true);
        child<QLineEdit>(w, "txtFlashFile")->setText(big);
        auto *cmbFlashFormat = child<QComboBox>(w, "cmbFlashFormat");
        QCOMPARE(cmbFlashFormat->currentData().toString(), QStringLiteral("a"));
        dialogText.clear();
        lc.clear();
        clickModalButton(150, QStringLiteral("Cancel"));
        child<QPushButton>(w, "btnFlashGo")->click();
        QVERIFY2(dialogText.contains(QStringLiteral("2048")), qPrintable(dialogText));
        QVERIFY2(dialogText.contains(QStringLiteral("1024")), qPrintable(dialogText));
        QTest::qWait(150);
        QVERIFY2(!lc.contains(QStringLiteral("fake-avrdude args:")), qPrintable(lc.all()));

        // Silent when the raw file fits
        const QString small = m_tmp->filePath(QStringLiteral("small.bin"));
        {
            QFile f(small);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(512, '\xA5'));
        }
        child<QLineEdit>(w, "txtFlashFile")->setText(small);
        dialogText.clear();
        lc.clear();
        child<QPushButton>(w, "btnFlashGo")->click();
        QTRY_VERIFY_WITH_TIMEOUT(lc.contains(QStringLiteral("fake-avrdude args:")), 8000);
        QVERIFY2(dialogText.isEmpty(), qPrintable(dialogText));
        QVERIFY2(lc.contains(QStringLiteral("flash:w:") + small + QStringLiteral(":r")), qPrintable(lc.all()));
        QTest::qWait(200);
    }

    void presetManagerDialogConstructs()
    {
        testutil::LogCollector lc;
        Presets presets(m_tmp->filePath(QStringLiteral("presets.xml")));
        QVERIFY(presets.load());
        if (presets.items().isEmpty())
            presets.add(PresetData(QStringLiteral("Default")));

        PresetData cur(QStringLiteral("Current"));
        cur.programmer = QStringLiteral("usbasp");
        PresetManagerDialog dlg(nullptr, presets, cur, lc.log);
        QVERIFY(presets.findByName(QStringLiteral("Default")) != nullptr);
    }
};

QTEST_MAIN(TestUi)
#include "test_ui.moc"
