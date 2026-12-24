// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "Paths.h"
#include "PresetData.h"

#include <QPoint>
#include <QRect>
#include <QSettings>
#include <QSize>
#include <QString>
#include <QStringList>
#include <memory>

namespace avrprogqt {

// Port of Config.cs (ConfigData) on top of QSettings (INI).
// See TASK.md section 8.1.1 for the rules implemented here.
class Settings
{
public:
    explicit Settings(const QString &filePath = paths::configFile());

    QString fileName() const { return m_fileName; }
    QSettings &raw() { return *m_settings; }
    const QSettings &raw() const { return *m_settings; }

    // Flushes pending changes; returns false if QSettings reports an error.
    bool sync();
    QSettings::Status status() const { return m_settings->status(); }

    int version() const { return m_settings->value(QStringLiteral("version"), 1).toInt(); }
    void setVersion(int v) { m_settings->setValue(QStringLiteral("version"), v); }

    bool toolTips() const { return m_settings->value(QStringLiteral("toolTips"), true).toBool(); }
    void setToolTips(bool v) { m_settings->setValue(QStringLiteral("toolTips"), v); }

    QString avrdudeLoc() const { return str(QStringLiteral("avrdudeLoc")); }
    void setAvrdudeLoc(const QString &v) { m_settings->setValue(QStringLiteral("avrdudeLoc"), v); }

    QString avrdudeConfLoc() const { return str(QStringLiteral("avrdudeConfLoc")); }
    void setAvrdudeConfLoc(const QString &v) { m_settings->setValue(QStringLiteral("avrdudeConfLoc"), v); }

    QString avrSizeLoc() const { return str(QStringLiteral("avrSizeLoc")); }
    void setAvrSizeLoc(const QString &v) { m_settings->setValue(QStringLiteral("avrSizeLoc"), v); }

    QString language() const { return str(QStringLiteral("language"), QStringLiteral("english")); }
    void setLanguage(const QString &v) { m_settings->setValue(QStringLiteral("language"), v); }

    bool usePreviousSettings() const
    {
        return m_settings->value(QStringLiteral("usePreviousSettings"), true).toBool();
    }
    void setUsePreviousSettings(bool v) { m_settings->setValue(QStringLiteral("usePreviousSettings"), v); }

    QStringList hiddenMCUs() const { return stringList(QStringLiteral("hiddenMCUs")); }
    void setHiddenMCUs(const QStringList &v) { m_settings->setValue(QStringLiteral("hiddenMCUs"), v); }

    QStringList hiddenProgrammers() const { return stringList(QStringLiteral("hiddenProgrammers")); }
    void setHiddenProgrammers(const QStringList &v)
    {
        m_settings->setValue(QStringLiteral("hiddenProgrammers"), v);
    }

    // Stored as plain integer keys window/x, window/y, window/width, window/height.
    bool hasWindowRect() const { return m_settings->contains(QStringLiteral("window/width")); }
    QRect windowRect() const;
    void setWindowRect(const QPoint &pos, const QSize &size);

    PresetData previousSettings();
    void setPreviousSettings(const PresetData &p);

private:
    QString str(const QString &key, const QString &def = QString()) const
    {
        return m_settings->value(key, def).toString();
    }
    QStringList stringList(const QString &key) const
    {
        const QVariant v = m_settings->value(key);
        if (!v.isValid())
            return {};
        const QStringList list = v.toStringList();
        return list;
    }

    QString m_fileName;
    std::unique_ptr<QSettings> m_settings;
};

} // namespace avrprogqt
