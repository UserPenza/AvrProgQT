// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QString>

namespace avrprogqt {

class Log;

// Port of Avr-size.cs.
class AvrSize
{
public:
    static constexpr int INVALID = -1;

    explicit AvrSize(Log &log);

    // Resolves the avr-size binary using the configured path (may be empty).
    void load(const QString &configuredLoc);

    bool isAvailable() const { return !m_binary.isEmpty(); }
    const QString &binary() const { return m_binary; }

    // Returns the total flash size in bytes of a hex/elf file, or INVALID.
    int size(const QString &file);

    // Parses the stdout of `avr-size <file>` (second line: text, data, ...).
    static int parseOutput(const QString &stdout);

private:
    Log &m_log;
    QString m_binary;
};

} // namespace avrprogqt
