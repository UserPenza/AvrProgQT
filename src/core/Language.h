// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QHash>
#include <QList>
#include <QPair>
#include <QString>
#include <QWidget>

namespace avrprogqt {

// Port of Language.cs.
class Language
{
public:
    static Language &instance();

    // Loads Languages/_meta.xml and <language>.xml from langsDir.
    // On failure returns false and sets *err (if non-null).
    bool load(const QString &langsDir, const QString &language, QString *err = nullptr);
    void clear();

    // Translation lookup, mirrors Language.cs get(): only keys starting with
    // '_' are looked up (leading underscore is stripped); unknown keys are
    // returned unchanged.
    QString get(const QString &key) const;

    // Language id (file name without extension) -> "Native name (English name)",
    // preserving the order from _meta.xml.
    const QList<QPair<QString, QString>> &languages() const { return m_languages; }

    // Current language file name (as passed to load()), e.g. "russian".
    const QString &currentLanguage() const { return m_currentLanguage; }

    // Translates text/title of widgets in the whole widget tree.
    void apply(QWidget *root) const;

private:
    Language() = default;
    QList<QPair<QString, QString>> m_languages;
    QString m_currentLanguage;
    QHash<QString, QString> m_translations;
};

} // namespace avrprogqt
