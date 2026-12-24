// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "AvrSize.h"

#include "AvrdudeRunner.h"
#include "Log.h"
#include "Paths.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QStringList>

namespace avrprogqt {

AvrSize::AvrSize(Log &log)
    : m_log(log)
{
}

void AvrSize::load(const QString &configuredLoc)
{
    m_binary = paths::resolveAvrSize(configuredLoc);

    const bool configuredUsable = !m_binary.isEmpty() && QFileInfo(m_binary).isFile()
                                  && QFileInfo(m_binary).isExecutable();
    if (!configuredLoc.isEmpty() && !configuredUsable) {
        // Wrong path selected by the user: fall back to auto-detection (PATH).
        const QString autoBin = paths::resolveAvrSize(QString());
        if (!autoBin.isEmpty() && QFileInfo(autoBin).isFile() && QFileInfo(autoBin).isExecutable()) {
            m_log.warning(QStringLiteral("_FALLBACK_USING"), {configuredLoc, autoBin});
            m_binary = autoBin;
            return;
        }
        m_binary.clear();
        m_log.error(QStringLiteral("_EXECMISSING"), {QStringLiteral("avr-size")});
        return;
    }

    if (!configuredUsable) {
        m_binary.clear();
        m_log.error(QStringLiteral("_EXECMISSING"), {QStringLiteral("avr-size")});
    }
}

int AvrSize::parseOutput(const QString &stdout)
{
    QStringList lines = stdout.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (QString &line : lines) {
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
    }
    lines.removeAll(QString());
    if (lines.size() < 2)
        return INVALID;

    const QStringList data = lines.at(1).split(QRegularExpression(QStringLiteral("[ \\t]+")),
                                               Qt::SkipEmptyParts);
    if (data.size() < 2)
        return INVALID;

    bool ok1 = false;
    bool ok2 = false;
    const int textSize = data.at(0).toInt(&ok1);
    const int dataSize = data.at(1).toInt(&ok2);
    Q_UNUSED(ok1);
    Q_UNUSED(ok2);
    return textSize + dataSize;
}

int AvrSize::size(const QString &file)
{
    if (file.isEmpty() || !QFileInfo(file).isFile())
        return INVALID;

    // Raw binary files (.eep/.bin/.raw) cannot be parsed by avr-size:
    // the occupied size is simply the file size on disk.
    const QString suffix = QFileInfo(file).suffix().toLower();
    if (suffix == QLatin1String("eep") || suffix == QLatin1String("bin")
        || suffix == QLatin1String("raw"))
        return static_cast<int>(QFileInfo(file).size());

    if (m_binary.isEmpty())
        return INVALID;

    const AvrdudeRunner::Result r =
        AvrdudeRunner::runSync(m_binary, {file}, 20000);
    if (!r.started || !r.finished)
        return INVALID;
    const int parsed = parseOutput(r.out);
    if (parsed != INVALID)
        return parsed;

    // avr-size could not determine the format: fall back to the file size for
    // binary-like files, otherwise report INVALID.
    return INVALID;
}

} // namespace avrprogqt
