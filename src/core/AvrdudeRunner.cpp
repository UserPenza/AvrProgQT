// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "AvrdudeRunner.h"

#include "Log.h"
#include "Paths.h"

#include <QFileInfo>

namespace avrprogqt {

AvrdudeRunner::Result AvrdudeRunner::runSync(const QString &binary, const QStringList &args, int timeoutMs)
{
    Result r;
    if (binary.isEmpty() || !QFileInfo(binary).isFile())
        return r;

    QProcess p;
    p.setProgram(binary);
    p.setArguments(args);
    p.setProcessChannelMode(QProcess::SeparateChannels);
    p.start();
    if (!p.waitForStarted(5000))
        return r;
    r.started = true;

    if (!p.waitForFinished(timeoutMs)) {
        p.kill();
        p.waitForFinished(1000);
        r.err = QString::fromLocal8Bit(p.readAllStandardError());
        r.out = QString::fromLocal8Bit(p.readAllStandardOutput());
        return r;
    }

    r.finished = true;
    r.exitCode = p.exitCode();
    r.out = QString::fromLocal8Bit(p.readAllStandardOutput());
    r.err = QString::fromLocal8Bit(p.readAllStandardError());
    return r;
}

QString AvrdudeRunner::parseVersion(const QString &stderrText)
{
    const int pos = stderrText.indexOf(QLatin1String("avrdude version"));
    if (pos < 0)
        return QString();
    const QString log = stderrText.mid(pos);
    const QStringList parts = log.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (parts.size() > 2)
        return QString(parts.at(2)).remove(QLatin1Char(','));
    return QString();
}

QString AvrdudeRunner::parseDetectedSignature(const QString &stderrText)
{
    const int sigIdx = stderrText.indexOf(QLatin1String("signature = "));
    if (sigIdx != -1 && stderrText.size() > sigIdx + 12 + 8) {
        return QString(stderrText.mid(sigIdx + 12, 8))
            .remove(QLatin1Char(' '))
            .remove(QLatin1String("0x"))
            .toLower();
    }
    // AVRDUDE v8.0 doesn't print out a signature if everything was successful.
    // Probably safe to assume it's an ATmega8 (see CmdLine.genReadSig()).
    if (!stderrText.toLower().contains(QLatin1String("error")))
        return QStringLiteral("1e9307");
    return QString();
}

AvrdudeRunner::AvrdudeRunner(Log &log, QObject *parent)
    : QObject(parent)
    , m_log(log)
{
}

void AvrdudeRunner::load(const QString &avrdudeLoc, const QString &confLoc)
{
    m_binary = paths::resolveAvrdude(avrdudeLoc);
    m_confLoc = paths::resolveAvrdudeConf(confLoc);

    if (m_binary.isEmpty() || !QFileInfo(m_binary).isFile()) {
        m_binary.clear();
        m_log.error(QStringLiteral("_EXECMISSING"), {QStringLiteral("avrdude")});
    }
    m_version.clear();
}

QString AvrdudeRunner::detectVersion()
{
    m_version.clear();
    if (m_binary.isEmpty())
        return m_version;

    // Mirrors Avrdude.getVersion(): run avrdude with no arguments and no -C flag.
    const Result r = runSync(m_binary, {}, 15000);
    if (!r.started)
        return m_version;

    QString v = parseVersion(r.err);
    if (v.isEmpty())
        v = parseVersion(r.out);
    m_version = v;
    return m_version;
}

bool AvrdudeRunner::isRunning() const
{
    return m_proc && m_proc->state() != QProcess::NotRunning;
}

QStringList AvrdudeRunner::withConf(const QStringList &args) const
{
    if (args.isEmpty() || m_confLoc.isEmpty())
        return args;
    QStringList out;
    out << QStringLiteral("-C") << m_confLoc << args;
    return out;
}

QString AvrdudeRunner::displayWithConf(const QString &display) const
{
    if (display.trimmed().isEmpty() || m_confLoc.isEmpty())
        return display;
    return QStringLiteral("-C \"%1\" %2").arg(m_confLoc, display);
}

void AvrdudeRunner::logInvocation(const QString &display) const
{
    const QString binName = QFileInfo(m_binary).fileName();
    m_log.writeLine(QStringLiteral(">>>: %1 %2").arg(binName, display), LogColor::Aqua);
}

bool AvrdudeRunner::runConsole(const CmdLine::Generated &gen, MemoryCallback onFinish)
{
    if (isRunning())
        return false;
    if (m_binary.isEmpty() || !QFileInfo(m_binary).isFile())
        return false;

    const QStringList args = withConf(gen.args);
    const QString display = displayWithConf(gen.display);

    m_log.write(QStringLiteral("~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~\n"), LogColor::Normal);
    logInvocation(display);

    m_consoleMode = true;
    m_outBuf.clear();
    m_errBuf.clear();
    m_callback = std::move(onFinish);

    m_proc = new QProcess(this);
    m_proc->setProgram(m_binary);
    m_proc->setArguments(args);
    m_proc->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &AvrdudeRunner::onReadyReadStdout);
    connect(m_proc, &QProcess::readyReadStandardError, this, &AvrdudeRunner::onReadyReadStderr);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &AvrdudeRunner::onFinished);

    emit processStarted();
    m_proc->start();
    return true;
}

bool AvrdudeRunner::runMemory(const CmdLine::Generated &gen, MemoryCallback onFinish)
{
    if (isRunning())
        return false;
    if (m_binary.isEmpty() || !QFileInfo(m_binary).isFile())
        return false;

    const QStringList args = withConf(gen.args);
    const QString display = displayWithConf(gen.display);

    m_log.write(QStringLiteral("~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~\n"), LogColor::Normal);
    logInvocation(display);

    m_consoleMode = false;
    m_outBuf.clear();
    m_errBuf.clear();
    m_callback = std::move(onFinish);

    m_proc = new QProcess(this);
    m_proc->setProgram(m_binary);
    m_proc->setArguments(args);
    m_proc->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &AvrdudeRunner::onReadyReadStdout);
    connect(m_proc, &QProcess::readyReadStandardError, this, &AvrdudeRunner::onReadyReadStderr);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &AvrdudeRunner::onFinished);

    emit processStarted();
    m_proc->start();
    return true;
}

void AvrdudeRunner::onReadyReadStdout()
{
    if (!m_proc)
        return;
    const QString text = QString::fromLocal8Bit(m_proc->readAllStandardOutput());
    if (text.isEmpty())
        return;
    if (m_consoleMode)
        m_log.write(text, LogColor::Normal);
    m_outBuf += text;
}

void AvrdudeRunner::onReadyReadStderr()
{
    if (!m_proc)
        return;
    const QString text = QString::fromLocal8Bit(m_proc->readAllStandardError());
    if (text.isEmpty())
        return;
    if (m_consoleMode)
        m_log.write(text, LogColor::Normal);
    m_errBuf += text;
}

void AvrdudeRunner::onFinished(int exitCode, QProcess::ExitStatus status)
{
    Q_UNUSED(status);
    if (!m_proc)
        return;

    // Drain remaining buffered data.
    onReadyReadStdout();
    onReadyReadStderr();

    const QString out = m_outBuf;
    const QString err = m_errBuf;
    MemoryCallback cb = std::move(m_callback);
    m_callback = nullptr;

    QProcess *proc = m_proc;
    m_proc = nullptr;
    proc->deleteLater();

    emit processFinished();

    if (cb)
        cb(out, err, exitCode);
}

bool AvrdudeRunner::kill()
{
    if (!isRunning())
        return false;
    m_proc->kill();
    return true;
}

} // namespace avrprogqt
