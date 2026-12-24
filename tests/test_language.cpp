// AvrProgQT - tests for Language (port of Language.cs)
#include "core/Language.h"
#include "core/Log.h"
#include "testutil.h"

#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QtTest>

using namespace avrprogqt;

class TestLanguage : public QObject
{
    Q_OBJECT

private slots:
    void loadsEnglish()
    {
        Language &lang = Language::instance();
        QString err;
        QVERIFY2(lang.load(testutil::dataDir() + QStringLiteral("/Languages"),
                           QStringLiteral("english"), &err),
                 qPrintable(err));
        QCOMPARE(lang.get(QStringLiteral("_FORCE")), QStringLiteral("Force (-F)"));
        QCOMPARE(lang.get(QStringLiteral("_DOPROGRAM")), QStringLiteral("Program!"));
        QCOMPARE(lang.get(QStringLiteral("_GRP_FUSELOCK")), QStringLiteral("Fuses && lock bits"));
        // Non-underscore keys are returned unchanged
        QCOMPARE(lang.get(QStringLiteral("FORCE")), QStringLiteral("FORCE"));
        QCOMPARE(lang.get(QStringLiteral("plain text")), QStringLiteral("plain text"));
        // Unknown keys are returned unchanged (with the underscore, as in C#)
        QCOMPARE(lang.get(QStringLiteral("_NO_SUCH_KEY")), QStringLiteral("_NO_SUCH_KEY"));
    }

    void listsLanguagesInMetaOrder()
    {
        Language &lang = Language::instance();
        QVERIFY(lang.load(testutil::dataDir() + QStringLiteral("/Languages"),
                          QStringLiteral("english")));
        const auto &langs = lang.languages();
        QCOMPARE(langs.size(), 18);
        QCOMPARE(langs.first().first, QStringLiteral("chinese-zh_CN"));
        QCOMPARE(langs.first().second, QStringLiteral("简体中文 (Simplified Chinese)"));

        bool foundRussian = false;
        for (const auto &l : langs) {
            if (l.first == QLatin1String("russian")) {
                foundRussian = true;
                QCOMPARE(l.second, QStringLiteral("Русский (Russian)"));
            }
        }
        QVERIFY(foundRussian);
    }

    void loadsRussian()
    {
        Language &lang = Language::instance();
        QVERIFY(lang.load(testutil::dataDir() + QStringLiteral("/Languages"),
                          QStringLiteral("russian")));
        const QString force = lang.get(QStringLiteral("_FORCE"));
        QVERIFY(!force.isEmpty());
        QVERIFY(force != QLatin1String("_FORCE"));
        QVERIFY(force != QLatin1String("Force (-F)"));
        QVERIFY(lang.get(QStringLiteral("_TOOLTIP_FLASHFILE")).contains(QStringLiteral(".hex")));
    }

    void appliesTranslationToWidgets()
    {
        Language &lang = Language::instance();
        QVERIFY(lang.load(testutil::dataDir() + QStringLiteral("/Languages"),
                          QStringLiteral("english")));

        QWidget root;
        auto *layout = new QVBoxLayout(&root);
        auto *group = new QGroupBox(QStringLiteral("_GRP_PRESET"), &root);
        auto *button = new QPushButton(QStringLiteral("_DOPROGRAM"), group);
        auto *label = new QLabel(QStringLiteral("_FLASHSZ"), group);
        auto *plain = new QLabel(QStringLiteral("Plain text"), group);
        layout->addWidget(group);
        group->setWindowTitle(QStringLiteral("_TITLE_OPTIONS"));
        group->setTitle(QStringLiteral("_GRP_PRESET"));

        lang.apply(&root);
        QCOMPARE(group->title(), QStringLiteral("Presets"));
        QCOMPARE(button->text(), QStringLiteral("Program!"));
        QCOMPARE(label->text(), QStringLiteral("Flash:"));
        QCOMPARE(plain->text(), QStringLiteral("Plain text"));

        root.setWindowTitle(QStringLiteral("_ABOUT"));
        lang.apply(&root);
        QCOMPARE(root.windowTitle(), QStringLiteral("About"));
    }

    void applyIsRepeatableAcrossLanguages()
    {
        Language &lang = Language::instance();
        QVERIFY(lang.load(testutil::dataDir() + QStringLiteral("/Languages"),
                          QStringLiteral("english")));
        QCOMPARE(lang.currentLanguage(), QStringLiteral("english"));

        QWidget root;
        auto *layout = new QVBoxLayout(&root);
        auto *group = new QGroupBox(QStringLiteral("_GRP_PRESET"), &root);
        auto *button = new QPushButton(QStringLiteral("_DOPROGRAM"), group);
        auto *label = new QLabel(QStringLiteral("_FLASHSZ"), group);
        layout->addWidget(group);
        lang.apply(&root);
        QCOMPARE(group->title(), QStringLiteral("Presets"));
        QCOMPARE(button->text(), QStringLiteral("Program!"));
        QCOMPARE(label->text(), QStringLiteral("Flash:"));

        // Switching the language and applying again must re-translate the same widgets
        // from their stored keys (no restart needed).
        QVERIFY(lang.load(testutil::dataDir() + QStringLiteral("/Languages"),
                          QStringLiteral("russian")));
        QCOMPARE(lang.currentLanguage(), QStringLiteral("russian"));
        lang.apply(&root);
        QCOMPARE(group->title(), lang.get(QStringLiteral("_GRP_PRESET")));
        QCOMPARE(button->text(), lang.get(QStringLiteral("_DOPROGRAM")));
        QCOMPARE(label->text(), lang.get(QStringLiteral("_FLASHSZ")));
        QVERIFY(button->text() != QStringLiteral("Program!"));

        // And back to English
        QVERIFY(lang.load(testutil::dataDir() + QStringLiteral("/Languages"),
                          QStringLiteral("english")));
        lang.apply(&root);
        QCOMPARE(button->text(), QStringLiteral("Program!"));
    }

    void missingLanguageFailsGracefully()
    {
        Language &lang = Language::instance();
        QString err;
        QVERIFY(!lang.load(testutil::dataDir() + QStringLiteral("/Languages"),
                           QStringLiteral("no_such_language"), &err));
        QVERIFY(!err.isEmpty());
        // After a failed load the language returns keys unchanged
        QCOMPARE(lang.get(QStringLiteral("_FORCE")), QStringLiteral("_FORCE"));
    }

    void duplicateKeyIsRejected()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile meta(dir.filePath(QStringLiteral("_meta.xml")));
        QVERIFY(meta.open(QIODevice::WriteOnly));
        meta.write("<languages><supported><x name=\"X\" ename=\"X\" file=\"xx\"/></supported></languages>");
        meta.close();

        QFile bad(dir.filePath(QStringLiteral("xx.xml")));
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write("<translation><data><string name=\"A\">1</string>"
                  "<string name=\"A\">2</string></data></translation>");
        bad.close();

        QString err;
        QVERIFY(!Language::instance().load(dir.path(), QStringLiteral("xx"), &err));
        QVERIFY(err.contains(QStringLiteral("Duplicate"), Qt::CaseInsensitive));
        QVERIFY(testutil::loadEnglish());
    }

    void formatSubstitution()
    {
        QCOMPARE(Log::format(QStringLiteral("Loaded {0} programmers and {1} MCUs"),
                             {QStringLiteral("184"), QStringLiteral("392")}),
                 QStringLiteral("Loaded 184 programmers and 392 MCUs"));
        QCOMPARE(Log::format(QStringLiteral("no placeholders"), {}), QStringLiteral("no placeholders"));
    }

    void logTranslatesMessages()
    {
        QVERIFY(testutil::loadEnglish());
        testutil::LogCollector lc;
        lc.log.error(QStringLiteral("_EXECMISSING"), {QStringLiteral("avrdude")});
        QVERIFY2(lc.contains(QStringLiteral("ERROR: avrdude is missing!")), qPrintable(lc.all()));

        lc.clear();
        lc.log.warning(QStringLiteral("_DETECTFAIL"));
        QVERIFY2(lc.contains(QStringLiteral("WARNING: Unable to detect MCU")), qPrintable(lc.all()));

        lc.clear();
        lc.log.success(QStringLiteral("_READHFUSE"));
        QVERIFY2(lc.contains(QStringLiteral("SUCCESS: Read high fuse")), qPrintable(lc.all()));
    }
};

QTEST_MAIN(TestLanguage)
#include "test_language.moc"
