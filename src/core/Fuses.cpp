// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "Fuses.h"

#include <QFile>
#include <QXmlStreamReader>

namespace avrprogqt {

QStringList FusesList::getBitNames(const QString &str)
{
    const QStringList b = str.split(QLatin1Char(','));
    if (b.size() != 8)
        return QStringList {QStringLiteral("?"), QStringLiteral("?"), QStringLiteral("?"),
                            QStringLiteral("?"), QStringLiteral("?"), QStringLiteral("?"),
                            QStringLiteral("?"), QStringLiteral("?")};
    return b;
}

FuseBitNames FusesList::defaultBitNames()
{
    FuseBitNames n;
    n.lfd = getBitNames(QString());
    n.hfd = getBitNames(QString());
    n.efd = getBitNames(QString());
    n.lbd = getBitNames(QString());
    return n;
}

const FuseBitNames &FusesList::get(const QString &signature) const
{
    static const FuseBitNames fallback = defaultBitNames();
    const auto it = m_items.constFind(signature);
    return it != m_items.constEnd() ? *it : fallback;
}

bool FusesList::load(const QString &path, QString *err)
{
    m_items.clear();

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        // Missing bits.xml: behave like AVRDUDESS if the file can't be read,
        // but let the caller decide whether to show an error.
        if (err)
            *err = QStringLiteral("Cannot open %1").arg(path);
        return false;
    }

    const QByteArray data = f.readAll();
    QXmlStreamReader xml(data);

    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != QLatin1String("mcu"))
            continue;

        const QString signature = xml.attributes().value(QLatin1String("signature")).toString();
        QString low, high, ext, lock;
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isEndElement() && xml.name() == QLatin1String("mcu"))
                break;
            if (!xml.isStartElement())
                continue;
            const QString tag = xml.name().toString();
            QString value;
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isCharacters())
                    value += xml.text();
                else if (xml.isEndElement())
                    break;
                else if (xml.isStartElement())
                    xml.skipCurrentElement();
            }
            if (tag == QLatin1String("low"))
                low = value;
            else if (tag == QLatin1String("high"))
                high = value;
            else if (tag == QLatin1String("ext"))
                ext = value;
            else if (tag == QLatin1String("lock"))
                lock = value;
        }

        FuseBitNames names;
        names.lfd = getBitNames(low);
        names.hfd = getBitNames(high);
        names.efd = getBitNames(ext);
        names.lbd = getBitNames(lock);
        if (!signature.isEmpty())
            m_items.insert(signature, names);
    }

    if (xml.hasError()) {
        if (err)
            *err = xml.errorString();
        return false;
    }
    return true;
}

} // namespace avrprogqt
