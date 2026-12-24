// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "core/Language.h"
#include "core/Log.h"
#include "core/Paths.h"
#include "core/Settings.h"
#include "core/Version.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QTimer>
#include <QTextStream>

using namespace avrprogqt;

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("AvrProgQT"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(kAppVersion));
    QCoreApplication::setOrganizationName(QStringLiteral("AvrProgQT"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("AvrProgQT %1 - a Qt 6 port of AVRDUDESS 2.20 (GUI for AVRDUDE)\n"
                       "Author: serj58penza")
            .arg(QLatin1String(kAppVersion)));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("preset"),
                                 QStringLiteral("Name of the preset to load on startup."));
    QCommandLineOption quitAfter(QStringLiteral("quit-after"),
                                 QStringLiteral("Quit automatically after <ms> milliseconds (for tests)."),
                                 QStringLiteral("ms"));
    parser.addOption(quitAfter);
    QCommandLineOption logStdout(QStringLiteral("log-to-stdout"),
                                 QStringLiteral("Mirror the console output to stdout (for tests)."));
    parser.addOption(logStdout);
    QCommandLineOption printSummary(QStringLiteral("print-summary"),
                                    QStringLiteral("Print detected configuration summary and exit (for tests)."));
    parser.addOption(printSummary);
    parser.process(app);

    Settings settings;

    QString langErr;
    const QString langsDir = paths::dataDir() + QStringLiteral("/Languages");
    if (!avrprogqt::Language::instance().load(langsDir, settings.language(), &langErr)) {
        QTextStream(stderr) << "Error loading languages: " << langErr << '\n';
        // Fall back to English so the UI is usable.
        avrprogqt::Language::instance().load(langsDir, QStringLiteral("english"), nullptr);
    }

    avrprogqt::Log log;
    const QString preset = parser.positionalArguments().value(0);

    avrprogqt::MainWindow window(log, settings, preset, parser.isSet(logStdout));
    window.show();
    QCoreApplication::processEvents();
    window.startup();

    if (parser.isSet(printSummary)) {
        QTextStream(stdout) << window.summary();
        return 0;
    }

    const int quitMs = parser.value(quitAfter).toInt();
    if (quitMs > 0)
        QTimer::singleShot(quitMs, &window, &QWidget::close);

    return app.exec();
}
