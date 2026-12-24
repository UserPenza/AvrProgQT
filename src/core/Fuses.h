// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QHash>
#include <QString>
#include <QStringList>

namespace avrprogqt {

// Port of FusesAndLocks.cs (bits.xml).
struct FuseBitNames {
    QStringList lfd; // 8 entries
    QStringList hfd;
    QStringList efd;
    QStringList lbd;
};

class FusesList
{
public:
    bool load(const QString &path, QString *err = nullptr);
    bool contains(const QString &signature) const { return m_items.contains(signature); }
    const FuseBitNames &get(const QString &signature) const;

    static QStringList getBitNames(const QString &str);
    static FuseBitNames defaultBitNames();

private:
    QHash<QString, FuseBitNames> m_items;
};

} // namespace avrprogqt
