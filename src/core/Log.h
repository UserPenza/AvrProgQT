// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "Language.h"

#include <QString>
#include <QStringList>
#include <functional>
#include <vector>

namespace avrprogqt {

enum class LogColor {
    Normal,
    Error,
    Warning,
    Success,
    Aqua,
    Pink,
};

// Port of Util console helpers (Util.consoleWrite/Error/Warning/Success).
class Log
{
public:
    using Sink = std::function<void(const QString &, LogColor)>;

    void setSink(Sink sink)
    {
        m_sinks.clear();
        if (sink)
            m_sinks.push_back(std::move(sink));
    }
    void addSink(Sink sink)
    {
        if (sink)
            m_sinks.push_back(std::move(sink));
    }

    // Raw output (no translation), used for process output.
    void write(const QString &text, LogColor color = LogColor::Normal);

    void writeLine();
    void writeLine(const QString &text, LogColor color = LogColor::Normal);
    // Translates `key` and substitutes args (mirrors Util.consoleWriteLine(key, args)).
    void writeLine(const QString &key, const QStringList &args, LogColor color = LogColor::Normal);

    void error(const QString &key, const QStringList &args = {});
    void warning(const QString &key, const QStringList &args = {});
    void success(const QString &key, const QStringList &args = {});

    void clear();

    // string.Format-style substitution of {0}, {1}, ...
    static QString format(const QString &tmpl, const QStringList &args);

private:
    std::vector<Sink> m_sinks;
};

} // namespace avrprogqt
