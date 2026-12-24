// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "PresetData.h"

#include <QList>
#include <QString>

namespace avrprogqt {

// Port of Presets.cs (presets.xml, "ArrayOfPreset"/"Preset" format v2.20).
class Presets
{
public:
    explicit Presets(const QString &filePath = QString());

    const QString &filePath() const { return m_filePath; }
    void setFilePath(const QString &path) { m_filePath = path; }

    const QList<PresetData> &items() const { return m_items; }

    bool load(QString *err = nullptr);
    bool save(QString *err = nullptr) const;

    void add(const PresetData &preset);
    bool removeByName(const QString &name);
    PresetData *findByName(const QString &name);
    const PresetData *findByName(const QString &name) const;

    // Ensure that the "Default" preset is the first item.
    void bumpDefault();

    static QList<PresetData> parseXml(const QByteArray &xml, bool *ok, QString *err = nullptr);
    static QByteArray toXml(const QList<PresetData> &items);

private:
    QString m_filePath;
    QList<PresetData> m_items;
};

} // namespace avrprogqt
