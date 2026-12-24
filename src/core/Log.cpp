// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "Log.h"

namespace avrprogqt {

void Log::write(const QString &text, LogColor color)
{
    for (auto &sink : m_sinks)
        sink(text, color);
}

void Log::writeLine()
{
    write(QStringLiteral("\n"), LogColor::Normal);
}

void Log::writeLine(const QString &text, LogColor color)
{
    const Language &lang = Language::instance();
    write(lang.get(text) + QLatin1Char('\n'), color);
}

void Log::writeLine(const QString &key, const QStringList &args, LogColor color)
{
    const Language &lang = Language::instance();
    write(format(lang.get(key), args) + QLatin1Char('\n'), color);
}

void Log::error(const QString &key, const QStringList &args)
{
    const Language &lang = Language::instance();
    const QString holder = format(lang.get(key), args);
    write(QStringLiteral("%1: %2\n").arg(lang.get(QStringLiteral("_ERRORUC")), holder), LogColor::Error);
}

void Log::warning(const QString &key, const QStringList &args)
{
    const Language &lang = Language::instance();
    const QString holder = format(lang.get(key), args);
    write(QStringLiteral("%1: %2\n").arg(lang.get(QStringLiteral("_WARNINGUC")), holder), LogColor::Warning);
}

void Log::success(const QString &key, const QStringList &args)
{
    const Language &lang = Language::instance();
    const QString holder = format(lang.get(key), args);
    write(QStringLiteral("%1: %2\n").arg(lang.get(QStringLiteral("_SUCCESSUC")), holder), LogColor::Success);
}

void Log::clear()
{
    for (auto &sink : m_sinks)
        sink(QString(), LogColor::Normal); // empty text is used as "clear" signal by the console sink
}

QString Log::format(const QString &tmpl, const QStringList &args)
{
    QString out = tmpl;
    for (int i = 0; i < args.size(); ++i)
        out.replace(QStringLiteral("{%1}").arg(i), args.at(i));
    return out;
}

} // namespace avrprogqt
