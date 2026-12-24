// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "AvrdudeConf.h"

#include "Log.h"
#include "Paths.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <algorithm>

namespace avrprogqt {

namespace {

QString trimChars(const QString &s, const QString &chars = QStringLiteral(" \";"))
{
    int start = 0;
    int end = s.size();
    while (start < end && chars.contains(s.at(start)))
        ++start;
    while (end > start && chars.contains(s.at(end - 1)))
        --end;
    return s.mid(start, end - start);
}

bool parseIntLikeCs(const QString &val, int *out)
{
    bool ok = false;
    int v = val.trimmed().toInt(&ok, 10);
    if (!ok) {
        QString hex = val.trimmed();
        if (hex.startsWith(QLatin1String("0x")))
            hex = hex.mid(2);
        v = hex.toInt(&ok, 16);
    }
    if (ok) {
        *out = v;
        return true;
    }
    return false;
}

} // namespace

QString fuseLockDescription(FuseLockType type)
{
    switch (type) {
    case FuseLockType::Hfuse:
        return QStringLiteral("hfuse");
    case FuseLockType::Lfuse:
        return QStringLiteral("lfuse");
    case FuseLockType::Efuse:
        return QStringLiteral("efuse");
    case FuseLockType::Fuse:
        return QStringLiteral("fuse");
    case FuseLockType::Lock:
        return QStringLiteral("lock");
    case FuseLockType::None:
        break;
    }
    return QString();
}

// --- Part ---------------------------------------------------------------

Part::Part(const QString &partId, const QString &partDesc, bool hasDesc, Part *parent)
    : id(partId)
    , m_desc(partDesc)
    , m_hasDesc(hasDesc)
    , m_parent(parent)
{
    ignore = id.startsWith(QLatin1Char('.'))
             || (hasDesc && partDesc.toLower().startsWith(QLatin1String("deprecated")));
}

QString Part::desc() const
{
    if (m_hasDesc)
        return m_desc;
    if (m_parent)
        return m_parent->desc();
    return QStringLiteral("?");
}

// --- Programmer ---------------------------------------------------------

Programmer::Programmer(const QString &partId, const QString &partDesc, bool hasDesc, Programmer *parent)
    : Part(partId, partDesc, hasDesc, parent)
{
}

bool Programmer::hide(const QStringList &hiddenIds) const
{
    return ignore || hiddenIds.contains(id);
}

// --- MCU ----------------------------------------------------------------

MCU::MCU(const QString &partId, const QString &partDesc, bool hasDesc, const QString &signature,
         bool hasSignature, int flash, int eeprom, MCU *parent, const QStringList &memoryTypes)
    : Part(partId, partDesc, hasDesc, parent)
    , m_flash(flash)
    , m_eeprom(eeprom)
    , m_signature(signature.toLower())
    , m_hasSignature(hasSignature)
    , m_memoryTypes(memoryTypes)
{
}

int MCU::flash() const
{
    if (m_flash != -1)
        return m_flash;
    const auto *p = static_cast<const MCU *>(m_parent);
    return p ? p->flash() : 0;
}

int MCU::eeprom() const
{
    if (m_eeprom != -1)
        return m_eeprom;
    const auto *p = static_cast<const MCU *>(m_parent);
    return p ? p->eeprom() : 0;
}

QString MCU::signature() const
{
    if (m_hasSignature)
        return m_signature;
    const auto *p = static_cast<const MCU *>(m_parent);
    return p ? p->signature() : QStringLiteral("?");
}

bool MCU::ignoreOnDetect() const
{
    return id.startsWith(QLatin1String("ata661")) || id.startsWith(QLatin1String("a661"));
}

bool MCU::hide(const QStringList &hiddenIds) const
{
    return ignore || hiddenIds.contains(id);
}

QStringList MCU::memoryTypes() const
{
    QStringList all = m_memoryTypes;
    if (const auto *p = static_cast<const MCU *>(m_parent))
        all.append(p->memoryTypes());
    return all;
}

// --- AvrdudeConf --------------------------------------------------------

QStringList AvrdudeConf::splitIds(const QString &idValue)
{
    static const QRegularExpression re(QStringLiteral("\"[\\s]*,[\\s]*\""));
    return idValue.split(re);
}

QString AvrdudeConf::formatMcuDesc(const QString &desc)
{
    return desc.toUpper()
        .replace(QLatin1String("XMEGA"), QLatin1String("xmega"))
        .replace(QLatin1String("MEGA"), QLatin1String("mega"))
        .replace(QLatin1String("TINY"), QLatin1String("tiny"));
}

QString AvrdudeConf::parseSignature(const QString &value)
{
    return QString(value).remove(QLatin1String("0x")).remove(QLatin1Char(' '));
}

int AvrdudeConf::activeProgrammers() const
{
    int n = 0;
    for (const auto &p : m_programmers) {
        if (!p->ignore)
            ++n;
    }
    return n;
}

int AvrdudeConf::activeMcus() const
{
    int n = 0;
    for (const auto &m : m_mcus) {
        if (!m->ignore)
            ++n;
    }
    return n;
}

void AvrdudeConf::savePart(bool isProgrammer, const QString &parentId, bool hasParent, const QString &id,
                           bool hasId, const QString &desc, bool hasDesc, const QString &signature,
                           bool hasSignature, int flash, int eeprom, const QStringList &memoryTypes)
{
    if (!hasId)
        return;

    const QStringList ids = splitIds(id);
    if (ids.size() > 1) {
        for (const QString &subId : ids)
            savePart(isProgrammer, parentId, hasParent, subId, true, desc, hasDesc, signature,
                     hasSignature, flash, eeprom, memoryTypes);
        return;
    }

    if (isProgrammer) {
        Programmer *parent = nullptr;
        if (hasParent) {
            for (const auto &p : m_programmers) {
                if (p->id == parentId) {
                    parent = p.get();
                    break;
                }
            }
        }
        m_programmers.push_back(std::make_unique<Programmer>(id, desc, hasDesc, parent));
    } else {
        const QString formattedDesc = hasDesc ? formatMcuDesc(desc) : QString();
        MCU *parent = nullptr;
        if (hasParent) {
            for (const auto &m : m_mcus) {
                if (m->id == parentId) {
                    parent = m.get();
                    break;
                }
            }
        }
        m_mcus.push_back(std::make_unique<MCU>(id, formattedDesc, hasDesc, signature, hasSignature, flash,
                                               eeprom, parent, memoryTypes));
    }
}

void AvrdudeConf::load(const QString &confLoc, Log &log)
{
    m_programmers.clear();
    m_mcus.clear();

    const QString confPath = paths::resolveAvrdudeConf(confLoc);
    if (confPath.isEmpty() || !QFileInfo(confPath).isFile()) {
        log.error(QStringLiteral("_AVRCONFMISSING"), {QStringLiteral("avrdude.conf")});
        return;
    }

    const QFileInfo fi(confPath);
    const QString fileName = fi.fileName();

    if (fi.size() > 10LL * 1024 * 1024) {
        log.error(QStringLiteral("_CONFIG_FILE_TOO_LARGE"), {fileName});
        return;
    }

    QFile f(confPath);
    if (!f.open(QIODevice::ReadOnly)) {
        log.error(QStringLiteral("_AVRCONFREADERROR"), {fileName, f.errorString()});
        return;
    }
    const QString content = QString::fromUtf8(f.readAll());
    const QStringList lines = content.split(QLatin1Char('\n'));

    enum class ParseMemType { None, Flash, Eeprom, Unknown };

    bool hasParent = false;
    QString parentId;
    bool hasId = false;
    QString id;
    bool hasDesc = false;
    QString desc;
    bool hasSignature = false;
    QString signature;
    int flash = -1;
    int eeprom = -1;
    QStringList memoryTypes;
    bool valid = false;
    ParseMemType memType = ParseMemType::None;
    bool isProgrammer = false;

    for (QString line : lines) {
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
        const QString s = line.trimmed();

        const bool lineProgrammer = s.startsWith(QLatin1String("programmer"));
        const bool linePart = s.startsWith(QLatin1String("part"));

        if (lineProgrammer || linePart) {
            hasParent = false;
            parentId.clear();
            hasId = false;
            id.clear();
            hasDesc = false;
            desc.clear();
            hasSignature = false;
            signature.clear();
            flash = -1;
            eeprom = -1;
            memoryTypes.clear();
            memType = ParseMemType::None;
            valid = true;

            const QStringList parts = s.split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (parts.size() > 2 && trimChars(parts.at(1)) == QLatin1String("parent")) {
                parentId = trimChars(parts.at(2));
                hasParent = true;
            }

            isProgrammer = lineProgrammer;
        } else if (s == QLatin1String(";")) {
            if (memType != ParseMemType::None) {
                memType = ParseMemType::None;
            } else {
                if (valid)
                    savePart(isProgrammer, parentId, hasParent, id, hasId, desc, hasDesc, signature,
                             hasSignature, flash, eeprom, memoryTypes);
                valid = false;
            }
        } else if (valid) {
            const int pos = s.indexOf(QLatin1Char('='));
            if (pos > 0) {
                const QString key = s.mid(0, pos - 1).trimmed();
                const QString val = trimChars(s.mid(pos + 1));

                if (key == QLatin1String("id")) {
                    id = val;
                    hasId = true;
                } else if (key == QLatin1String("desc")) {
                    desc = val;
                    hasDesc = true;
                } else if (key == QLatin1String("signature")) {
                    signature = parseSignature(val);
                    hasSignature = true;
                } else if (key == QLatin1String("size") && memType != ParseMemType::None
                           && memType != ParseMemType::Unknown) {
                    int memTmp = 0;
                    if (parseIntLikeCs(val, &memTmp)) {
                        if (memType == ParseMemType::Flash)
                            flash = memTmp;
                        else if (memType == ParseMemType::Eeprom)
                            eeprom = memTmp;
                    }
                }
            } else if (s.startsWith(QLatin1String("memory"))) {
                const int quote = s.indexOf(QLatin1Char('"'));
                if (quote > -1) {
                    const QString mem = trimChars(s.mid(quote - 1)).toLower();
                    if (mem == QLatin1String("flash"))
                        memType = ParseMemType::Flash;
                    else if (mem == QLatin1String("eeprom"))
                        memType = ParseMemType::Eeprom;
                    else
                        memType = ParseMemType::Unknown;

                    memoryTypes.append(mem);
                }
            }
        }
    }

    std::sort(m_programmers.begin(), m_programmers.end(),
              [](const std::unique_ptr<Programmer> &a, const std::unique_ptr<Programmer> &b) {
                  return QString::compare(a->id, b->id, Qt::CaseSensitive) < 0;
              });
    std::sort(m_mcus.begin(), m_mcus.end(),
              [](const std::unique_ptr<MCU> &a, const std::unique_ptr<MCU> &b) {
                  return QString::compare(a->desc(), b->desc(), Qt::CaseSensitive) < 0;
              });

    if (m_programmers.empty() && m_mcus.empty())
        log.error(QStringLiteral("_NOTHING_FOUND_IN_CONFIG_FILE"), {fileName});
    else
        log.writeLine(QStringLiteral("_CONFIG_LOADED_PROGS_MCUS"),
                      QStringList {QString::number(activeProgrammers()), QString::number(activeMcus())});
}

} // namespace avrprogqt
