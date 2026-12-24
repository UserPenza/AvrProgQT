// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <memory>
#include <vector>

namespace avrprogqt {

class Log;

enum class FuseLockType {
    None,
    Hfuse,
    Lfuse,
    Efuse,
    Fuse,
    Lock,
};

// Description attribute of FuseLockType in Avrdude.cs.
QString fuseLockDescription(FuseLockType type);

// Port of Part.cs.
class Part
{
public:
    Part(const QString &id, const QString &desc, bool hasDesc, Part *parent = nullptr);
    virtual ~Part() = default;

    QString id;
    bool ignore = false;

    QString desc() const;
    Part *parent() const { return m_parent; }

protected:
    QString m_desc;
    bool m_hasDesc = false;
    Part *m_parent = nullptr;
};

// Port of Programmer.cs.
class Programmer : public Part
{
public:
    Programmer(const QString &id, const QString &desc, bool hasDesc, Programmer *parent = nullptr);
    bool hide(const QStringList &hiddenIds) const;
};

// Port of MCU.cs.
class MCU : public Part
{
public:
    MCU(const QString &id, const QString &desc, bool hasDesc, const QString &signature, bool hasSignature,
        int flash, int eeprom, MCU *parent, const QStringList &memoryTypes);

    int flash() const;
    int eeprom() const;
    QString signature() const;
    bool ignoreOnDetect() const;
    bool hide(const QStringList &hiddenIds) const;
    QStringList memoryTypes() const;

private:
    int m_flash = -1;
    int m_eeprom = -1;
    QString m_signature;
    bool m_hasSignature = false;
    QStringList m_memoryTypes;
};

// Port of the avrdude.conf parser in Avrdude.cs.
class AvrdudeConf
{
public:
    AvrdudeConf() = default;

    // Loads avrdude.conf. confLoc may be empty (auto-detect). Messages are
    // written to log using the translation keys of the original.
    void load(const QString &confLoc, Log &log);

    const std::vector<std::unique_ptr<Programmer>> &programmers() const { return m_programmers; }
    const std::vector<std::unique_ptr<MCU>> &mcus() const { return m_mcus; }

    int activeProgrammers() const;
    int activeMcus() const;

    // Exposed for unit tests.
    static QStringList splitIds(const QString &idValue);
    static QString formatMcuDesc(const QString &desc);
    static QString parseSignature(const QString &value);

private:
    void savePart(bool isProgrammer, const QString &parentId, bool hasParent, const QString &id, bool hasId,
                  const QString &desc, bool hasDesc, const QString &signature, bool hasSignature, int flash,
                  int eeprom, const QStringList &memoryTypes);

    std::vector<std::unique_ptr<Programmer>> m_programmers;
    std::vector<std::unique_ptr<MCU>> m_mcus;
};

} // namespace avrprogqt
