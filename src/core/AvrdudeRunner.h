// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "AvrdudeConf.h"
#include "CmdLine.h"

#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <functional>

namespace avrprogqt {

class Log;

// Port of Executable.cs + the process-related parts of Avrdude.cs.
class AvrdudeRunner : public QObject
{
    Q_OBJECT
public:
    struct Result {
        bool started = false;
        bool finished = false;
        int exitCode = -1;
        QString out;
        QString err;
    };

    // Blocks until the process finishes or the timeout expires.
    static Result runSync(const QString &binary, const QStringList &args, int timeoutMs = 20000);

    // Robust version parsing for AVRDUDE 8.2+ ("avrdude version 8.3 https://...")
    // and older formats ("avrdude version 6.3, ...").
    static QString parseVersion(const QString &stderrText);

    // Parses the MCU signature from "avrdude -c ... -p m8 -U signature:r:-:h"-like output.
    static QString parseDetectedSignature(const QString &stderrText);

    explicit AvrdudeRunner(Log &log, QObject *parent = nullptr);

    // Resolves the avrdude binary and stores the config path (mirrors Avrdude.load()).
    void load(const QString &avrdudeLoc, const QString &confLoc);

    const QString &binary() const { return m_binary; }
    const QString &confLoc() const { return m_confLoc; }
    const QString &version() const { return m_version; }

    // Runs "avrdude" without -C to query the version (same trick as Avrdude.getVersion()).
    QString detectVersion();

    bool isRunning() const;

    // Callback receives stdout, stderr and the exit code of the finished process.
    using MemoryCallback = std::function<void(const QString &out, const QString &err, int exitCode)>;

    // Runs with output streamed to the console log. If onFinish is set, it is
    // called when the process finishes (with captured stdout/stderr/exit code).
    bool runConsole(const CmdLine::Generated &gen, MemoryCallback onFinish = nullptr);

    // Runs with output captured in memory; callback receives stdout, stderr, exit code.
    bool runMemory(const CmdLine::Generated &gen, MemoryCallback onFinish);

    bool kill();

signals:
    void processStarted();
    void processFinished();

private slots:
    void onReadyReadStdout();
    void onReadyReadStderr();
    void onFinished(int exitCode, QProcess::ExitStatus status);

private:
    QStringList withConf(const QStringList &args) const;
    QString displayWithConf(const QString &display) const;
    void logInvocation(const QString &display) const;

    Log &m_log;
    QString m_binary;
    QString m_confLoc;
    QString m_version;

    QProcess *m_proc = nullptr;
    bool m_consoleMode = true;
    QString m_outBuf;
    QString m_errBuf;
    MemoryCallback m_callback;
};

} // namespace avrprogqt
