// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "Paths.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QStandardPaths>

namespace avrprogqt::paths {
namespace {

bool envBool(const char *name)
{
    const QByteArray v = qgetenv(name).trimmed().toLower();
    return v == "1" || v == "true" || v == "yes";
}

QString envStr(const char *name)
{
    return QString::fromLocal8Bit(qgetenv(name)).trimmed();
}

bool isDataDir(const QString &dir)
{
    if (dir.isEmpty())
        return false;
    const QDir d(dir);
    return d.exists() && d.exists(QStringLiteral("bits.xml"));
}

} // namespace

QString appDir()
{
    return QCoreApplication::applicationDirPath();
}

QString portableBaseDir()
{
    const QString appImage = envStr("APPIMAGE");
    if (!appImage.isEmpty())
        return QFileInfo(appImage).absolutePath();
    return appDir();
}

bool isPortable()
{
    if (envBool("AVRPROGQT_PORTABLE"))
        return true;
    QFile f(portableBaseDir() + QStringLiteral("/portable.txt"));
    if (!f.open(QIODevice::ReadOnly))
        return false;
    const QByteArray b = f.read(1);
    return b.size() == 1 && b.at(0) == 'Y';
}

QString dataDir()
{
    const QString envDir = envStr("AVRPROGQT_DATA_DIR");
    if (isDataDir(envDir))
        return envDir;

    const QString dir = appDir();
    const QStringList candidates {
        dir + QStringLiteral("/../share/AvrProgQT"),
        dir + QStringLiteral("/data"),
        dir + QStringLiteral("/../data"),
#ifdef AVRPROGQT_SOURCE_DATA_DIR
        QStringLiteral(AVRPROGQT_SOURCE_DATA_DIR),
#endif
    };
    for (const QString &c : candidates) {
        if (isDataDir(c))
            return QDir::cleanPath(c);
    }
    // Fall back to the first candidate so error messages point somewhere sensible.
    return QDir::cleanPath(candidates.first());
}

QString configDir()
{
    const QString envDir = envStr("AVRPROGQT_CONFIG_DIR");
    if (!envDir.isEmpty())
        return envDir;

    QString base = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    if (base.isEmpty())
        base = QDir::homePath() + QStringLiteral("/.config");
    return base + QStringLiteral("/AvrProgQT");
}

QString configFile()
{
    if (isPortable())
        return portableBaseDir() + QStringLiteral("/AvrProgQT.ini");
    return configDir() + QStringLiteral("/AvrProgQT.conf");
}

QString presetsFile()
{
    if (isPortable())
        return portableBaseDir() + QStringLiteral("/presets.xml");
    return configDir() + QStringLiteral("/presets.xml");
}

QString findInPath(const QString &name)
{
    const QString found = QStandardPaths::findExecutable(name);
    if (!found.isEmpty())
        return found;

    const QStringList dirs = QProcessEnvironment::systemEnvironment()
                                 .value(QStringLiteral("PATH"))
                                 .split(QLatin1Char(':'), Qt::SkipEmptyParts);
    for (const QString &d : dirs) {
        const QString p = d + QLatin1Char('/') + name;
        if (QFileInfo(p).isFile())
            return p;
    }
    return {};
}

QString resolveAvrdudeConf(const QString &configured)
{
    if (!configured.isEmpty())
        return configured;

    const QString app = appDir();
    const QStringList candidates {
        app + QStringLiteral("/../share/avrdude/avrdude.conf"),
        QStringLiteral("/etc/avrdude.conf"),
        QStringLiteral("/usr/local/etc/avrdude.conf"),
        app + QStringLiteral("/avrdude.conf"),
        QDir::homePath() + QStringLiteral("/AVR/avrdude/etc/avrdude.conf"),
        QDir::currentPath() + QStringLiteral("/avrdude.conf"),
    };
    for (const QString &c : candidates) {
        if (QFileInfo(c).isFile())
            return QDir::cleanPath(c);
    }
    return {};
}

QString resolveAvrdude(const QString &configured)
{
    if (!configured.isEmpty())
        return configured;

    const QString app = appDir();
    const QStringList candidates {
        app + QStringLiteral("/avrdude"),
        QDir::homePath() + QStringLiteral("/AVR/avrdude/bin/avrdude"),
    };
    for (const QString &c : candidates) {
        if (QFileInfo(c).isFile())
            return QDir::cleanPath(c);
    }
    return findInPath(QStringLiteral("avrdude"));
}

QString resolveAvrSize(const QString &configured)
{
    if (!configured.isEmpty())
        return configured;

    const QString app = appDir();
    const QStringList candidates {
        app + QStringLiteral("/avr-size"),
        QDir::currentPath() + QStringLiteral("/avr-size"),
    };
    for (const QString &c : candidates) {
        if (QFileInfo(c).isFile())
            return QDir::cleanPath(c);
    }
    return findInPath(QStringLiteral("avr-size"));
}

} // namespace avrprogqt::paths
