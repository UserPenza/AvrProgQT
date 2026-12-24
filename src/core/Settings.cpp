// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "Settings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace avrprogqt {

Settings::Settings(const QString &filePath)
    : m_fileName(filePath)
    , m_settings(std::make_unique<QSettings>(filePath, QSettings::IniFormat))
{
    // A corrupt INI file must not break the application: move it aside and
    // start with a clean configuration (see TASK.md section 8.1.1).
    if (m_settings->status() != QSettings::NoError) {
        const QString backup = filePath + QStringLiteral(".corrupt");
        QFile::remove(backup);
        QFile::rename(filePath, backup);
        m_settings = std::make_unique<QSettings>(filePath, QSettings::IniFormat);
    }
    if (!m_settings->contains(QStringLiteral("version")))
        m_settings->setValue(QStringLiteral("version"), 1);
}

bool Settings::sync()
{
    const QFileInfo fi(m_fileName);
    if (!fi.absolutePath().isEmpty())
        QDir().mkpath(fi.absolutePath());

    if (m_settings->status() != QSettings::NoError) {
        // The INI file could not be parsed: keep a copy of the broken file
        // and recreate the settings backend instead of failing forever.
        m_settings->clear();
        m_settings->sync();
    }
    if (m_settings->status() != QSettings::NoError) {
        const QString backup = m_fileName + QStringLiteral(".corrupt");
        QFile::remove(backup);
        QFile::rename(m_fileName, backup);
        m_settings = std::make_unique<QSettings>(m_fileName, QSettings::IniFormat);
        m_settings->setValue(QStringLiteral("version"), 1);
    }

    m_settings->sync();
    return m_settings->status() == QSettings::NoError;
}

QRect Settings::windowRect() const
{
    const int w = m_settings->value(QStringLiteral("window/width"), 0).toInt();
    const int h = m_settings->value(QStringLiteral("window/height"), 0).toInt();
    const int x = m_settings->value(QStringLiteral("window/x"), 0).toInt();
    const int y = m_settings->value(QStringLiteral("window/y"), 0).toInt();
    return QRect(QPoint(x, y), QSize(w, h));
}

void Settings::setWindowRect(const QPoint &pos, const QSize &size)
{
    m_settings->setValue(QStringLiteral("window/x"), pos.x());
    m_settings->setValue(QStringLiteral("window/y"), pos.y());
    m_settings->setValue(QStringLiteral("window/width"), size.width());
    m_settings->setValue(QStringLiteral("window/height"), size.height());
}

PresetData Settings::previousSettings()
{
    PresetData p;
    m_settings->beginGroup(QStringLiteral("previousSettings"));
    p.name = m_settings->value(QStringLiteral("name"), QString()).toString();
    p.programmer = m_settings->value(QStringLiteral("programmer"), QString()).toString();
    p.mcu = m_settings->value(QStringLiteral("mcu"), QString()).toString();
    p.port = m_settings->value(QStringLiteral("port"), QString()).toString();
    p.baud = m_settings->value(QStringLiteral("baud"), QString()).toString();
    p.bitclock = m_settings->value(QStringLiteral("bitclock"), QString()).toString();
    p.flashFile = m_settings->value(QStringLiteral("flashFile"), QString()).toString();
    p.flashFormat = m_settings->value(QStringLiteral("flashFormat"), QStringLiteral("a")).toString();
    p.flashOp = m_settings->value(QStringLiteral("flashOp"), QStringLiteral("w")).toString();
    p.EEPROMFile = m_settings->value(QStringLiteral("EEPROMFile"), QString()).toString();
    p.EEPROMFormat = m_settings->value(QStringLiteral("EEPROMFormat"), QStringLiteral("a")).toString();
    p.EEPROMOp = m_settings->value(QStringLiteral("EEPROMOp"), QStringLiteral("w")).toString();
    p.force = m_settings->value(QStringLiteral("force"), false).toBool();
    p.disableVerify = m_settings->value(QStringLiteral("disableVerify"), false).toBool();
    p.disableFlashErase = m_settings->value(QStringLiteral("disableFlashErase"), false).toBool();
    p.eraseFlashAndEEPROM = m_settings->value(QStringLiteral("eraseFlashAndEEPROM"), false).toBool();
    p.doNotWrite = m_settings->value(QStringLiteral("doNotWrite"), false).toBool();
    p.lfuse = m_settings->value(QStringLiteral("lfuse"), QString()).toString();
    p.hfuse = m_settings->value(QStringLiteral("hfuse"), QString()).toString();
    p.efuse = m_settings->value(QStringLiteral("efuse"), QString()).toString();
    p.setFuses = m_settings->value(QStringLiteral("setFuses"), false).toBool();
    p.lockBits = m_settings->value(QStringLiteral("lockBits"), QString()).toString();
    p.setLock = m_settings->value(QStringLiteral("setLock"), false).toBool();
    p.additional = m_settings->value(QStringLiteral("additional"), QString()).toString();
    p.verbosity = m_settings->value(QStringLiteral("verbosity"), 0).toInt();
    m_settings->endGroup();
    if (p.flashFormat.isEmpty())
        p.flashFormat = QStringLiteral("a");
    if (p.flashOp.isEmpty())
        p.flashOp = QStringLiteral("w");
    if (p.EEPROMFormat.isEmpty())
        p.EEPROMFormat = QStringLiteral("a");
    if (p.EEPROMOp.isEmpty())
        p.EEPROMOp = QStringLiteral("w");
    return p;
}

void Settings::setPreviousSettings(const PresetData &p)
{
    m_settings->beginGroup(QStringLiteral("previousSettings"));
    m_settings->setValue(QStringLiteral("name"), p.name);
    m_settings->setValue(QStringLiteral("programmer"), p.programmer);
    m_settings->setValue(QStringLiteral("mcu"), p.mcu);
    m_settings->setValue(QStringLiteral("port"), p.port);
    m_settings->setValue(QStringLiteral("baud"), p.baud);
    m_settings->setValue(QStringLiteral("bitclock"), p.bitclock);
    m_settings->setValue(QStringLiteral("flashFile"), p.flashFile);
    m_settings->setValue(QStringLiteral("flashFormat"), p.flashFormat);
    m_settings->setValue(QStringLiteral("flashOp"), p.flashOp);
    m_settings->setValue(QStringLiteral("EEPROMFile"), p.EEPROMFile);
    m_settings->setValue(QStringLiteral("EEPROMFormat"), p.EEPROMFormat);
    m_settings->setValue(QStringLiteral("EEPROMOp"), p.EEPROMOp);
    m_settings->setValue(QStringLiteral("force"), p.force);
    m_settings->setValue(QStringLiteral("disableVerify"), p.disableVerify);
    m_settings->setValue(QStringLiteral("disableFlashErase"), p.disableFlashErase);
    m_settings->setValue(QStringLiteral("eraseFlashAndEEPROM"), p.eraseFlashAndEEPROM);
    m_settings->setValue(QStringLiteral("doNotWrite"), p.doNotWrite);
    m_settings->setValue(QStringLiteral("lfuse"), p.lfuse);
    m_settings->setValue(QStringLiteral("hfuse"), p.hfuse);
    m_settings->setValue(QStringLiteral("efuse"), p.efuse);
    m_settings->setValue(QStringLiteral("setFuses"), p.setFuses);
    m_settings->setValue(QStringLiteral("lockBits"), p.lockBits);
    m_settings->setValue(QStringLiteral("setLock"), p.setLock);
    m_settings->setValue(QStringLiteral("additional"), p.additional);
    m_settings->setValue(QStringLiteral("verbosity"), p.verbosity);
    m_settings->endGroup();
}

} // namespace avrprogqt
