// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "Presets.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace avrprogqt {

namespace {

QString boolStr(bool v)
{
    return v ? QStringLiteral("true") : QStringLiteral("false");
}

bool parseBool(const QString &s)
{
    return s.trimmed().compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
}

void writeField(QXmlStreamWriter &w, const QString &tag, const QString &value)
{
    w.writeTextElement(tag, value);
}

void writeField(QXmlStreamWriter &w, const QString &tag, bool value)
{
    w.writeTextElement(tag, boolStr(value));
}

void writeField(QXmlStreamWriter &w, const QString &tag, int value)
{
    w.writeTextElement(tag, QString::number(value));
}

} // namespace

Presets::Presets(const QString &filePath)
    : m_filePath(filePath)
{
}

bool Presets::load(QString *err)
{
    m_items.clear();

    QFile f(m_filePath);
    if (!f.exists()) {
        // Missing file is not an error, mirrors Presets.cs (keeps list empty).
        return true;
    }
    if (!f.open(QIODevice::ReadOnly)) {
        if (err)
            *err = QStringLiteral("Cannot open %1").arg(m_filePath);
        return false;
    }
    const QByteArray data = f.readAll();
    bool ok = false;
    m_items = parseXml(data, &ok, err);
    if (!ok) {
        m_items.clear();
        return false;
    }
    return true;
}

bool Presets::save(QString *err) const
{
    const QFileInfo fi(m_filePath);
    if (!QDir().mkpath(fi.absolutePath())) {
        if (err)
            *err = QStringLiteral("Cannot create directory %1").arg(fi.absolutePath());
        return false;
    }

    QSaveFile f(m_filePath);
    if (!f.open(QIODevice::WriteOnly)) {
        if (err)
            *err = QStringLiteral("Cannot write %1: %2").arg(m_filePath, f.errorString());
        return false;
    }
    const QByteArray xml = toXml(m_items);
    if (f.write(xml) != xml.size()) {
        if (err)
            *err = QStringLiteral("Write error on %1").arg(m_filePath);
        f.cancelWriting();
        return false;
    }
    if (!f.commit()) {
        if (err)
            *err = QStringLiteral("Cannot commit %1: %2").arg(m_filePath, f.errorString());
        return false;
    }
    return true;
}

void Presets::add(const PresetData &preset)
{
    m_items.append(preset);
    bumpDefault();
}

bool Presets::removeByName(const QString &name)
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).name == name) {
            m_items.removeAt(i);
            bumpDefault();
            return true;
        }
    }
    return false;
}

PresetData *Presets::findByName(const QString &name)
{
    for (PresetData &p : m_items) {
        if (p.name == name)
            return &p;
    }
    return nullptr;
}

const PresetData *Presets::findByName(const QString &name) const
{
    for (const PresetData &p : m_items) {
        if (p.name == name)
            return &p;
    }
    return nullptr;
}

void Presets::bumpDefault()
{
    for (int i = 1; i < m_items.size(); ++i) {
        if (m_items.at(i).name == QLatin1String("Default")) {
            const PresetData p = m_items.takeAt(i);
            m_items.prepend(p);
            return;
        }
    }
}

QList<PresetData> Presets::parseXml(const QByteArray &xmlData, bool *ok, QString *err)
{
    QList<PresetData> result;
    QXmlStreamReader xml(xmlData);

    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != QLatin1String("Preset"))
            continue;

        PresetData p;
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isEndElement() && xml.name() == QLatin1String("Preset"))
                break;
            if (!xml.isStartElement())
                continue;

            const QString tag = xml.name().toString();
            QString value;
            // Read element text (supports empty elements such as <port />).
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isCharacters()) {
                    value += xml.text();
                } else if (xml.isEndElement()) {
                    break;
                } else if (xml.isStartElement()) {
                    xml.skipCurrentElement();
                }
            }

            if (tag == QLatin1String("name"))
                p.name = value;
            else if (tag == QLatin1String("programmer"))
                p.programmer = value;
            else if (tag == QLatin1String("mcu"))
                p.mcu = value;
            else if (tag == QLatin1String("port"))
                p.port = value;
            else if (tag == QLatin1String("baud"))
                p.baud = value;
            else if (tag == QLatin1String("bitclock"))
                p.bitclock = value;
            else if (tag == QLatin1String("flashFile"))
                p.flashFile = value;
            else if (tag == QLatin1String("flashFormat"))
                p.flashFormat = value.isEmpty() ? QStringLiteral("a") : value;
            else if (tag == QLatin1String("flashOp"))
                p.flashOp = value.isEmpty() ? QStringLiteral("w") : value;
            else if (tag == QLatin1String("EEPROMFile"))
                p.EEPROMFile = value;
            else if (tag == QLatin1String("EEPROMFormat"))
                p.EEPROMFormat = value.isEmpty() ? QStringLiteral("a") : value;
            else if (tag == QLatin1String("EEPROMOp"))
                p.EEPROMOp = value.isEmpty() ? QStringLiteral("w") : value;
            else if (tag == QLatin1String("force"))
                p.force = parseBool(value);
            else if (tag == QLatin1String("disableVerify"))
                p.disableVerify = parseBool(value);
            else if (tag == QLatin1String("disableFlashErase"))
                p.disableFlashErase = parseBool(value);
            else if (tag == QLatin1String("eraseFlashAndEEPROM"))
                p.eraseFlashAndEEPROM = parseBool(value);
            else if (tag == QLatin1String("doNotWrite"))
                p.doNotWrite = parseBool(value);
            else if (tag == QLatin1String("lfuse"))
                p.lfuse = value;
            else if (tag == QLatin1String("hfuse"))
                p.hfuse = value;
            else if (tag == QLatin1String("efuse"))
                p.efuse = value;
            else if (tag == QLatin1String("setFuses"))
                p.setFuses = parseBool(value);
            else if (tag == QLatin1String("lockBits"))
                p.lockBits = value;
            else if (tag == QLatin1String("setLock"))
                p.setLock = parseBool(value);
            else if (tag == QLatin1String("additional"))
                p.additional = value;
            else if (tag == QLatin1String("verbosity"))
                p.verbosity = value.toInt();
        }
        result.append(p);
    }

    if (xml.hasError()) {
        if (ok)
            *ok = false;
        if (err)
            *err = xml.errorString();
        return {};
    }
    if (ok)
        *ok = true;
    return result;
}

QByteArray Presets::toXml(const QList<PresetData> &items)
{
    QByteArray out;
    QXmlStreamWriter w(&out);
    w.setAutoFormatting(true);
    w.setAutoFormattingIndent(2);
    w.writeStartDocument(QStringLiteral("1.0"));
    w.writeStartElement(QStringLiteral("ArrayOfPreset"));
    w.writeAttribute(QStringLiteral("xmlns:xsi"), QStringLiteral("http://www.w3.org/2001/XMLSchema-instance"));
    w.writeAttribute(QStringLiteral("xmlns:xsd"), QStringLiteral("http://www.w3.org/2001/XMLSchema"));

    for (const PresetData &p : items) {
        w.writeStartElement(QStringLiteral("Preset"));
        writeField(w, QStringLiteral("programmer"), p.programmer);
        writeField(w, QStringLiteral("mcu"), p.mcu);
        writeField(w, QStringLiteral("port"), p.port);
        writeField(w, QStringLiteral("baud"), p.baud);
        writeField(w, QStringLiteral("bitclock"), p.bitclock);
        writeField(w, QStringLiteral("flashFile"), p.flashFile);
        writeField(w, QStringLiteral("flashFormat"), p.flashFormat);
        writeField(w, QStringLiteral("flashOp"), p.flashOp);
        writeField(w, QStringLiteral("EEPROMFile"), p.EEPROMFile);
        writeField(w, QStringLiteral("EEPROMFormat"), p.EEPROMFormat);
        writeField(w, QStringLiteral("EEPROMOp"), p.EEPROMOp);
        writeField(w, QStringLiteral("force"), p.force);
        writeField(w, QStringLiteral("disableVerify"), p.disableVerify);
        writeField(w, QStringLiteral("disableFlashErase"), p.disableFlashErase);
        writeField(w, QStringLiteral("eraseFlashAndEEPROM"), p.eraseFlashAndEEPROM);
        writeField(w, QStringLiteral("doNotWrite"), p.doNotWrite);
        writeField(w, QStringLiteral("lfuse"), p.lfuse);
        writeField(w, QStringLiteral("hfuse"), p.hfuse);
        writeField(w, QStringLiteral("efuse"), p.efuse);
        writeField(w, QStringLiteral("setFuses"), p.setFuses);
        writeField(w, QStringLiteral("lockBits"), p.lockBits);
        writeField(w, QStringLiteral("setLock"), p.setLock);
        writeField(w, QStringLiteral("additional"), p.additional);
        writeField(w, QStringLiteral("verbosity"), p.verbosity);
        writeField(w, QStringLiteral("name"), p.name);
        w.writeEndElement(); // Preset
    }

    w.writeEndElement(); // ArrayOfPreset
    w.writeEndDocument();
    return out;
}

} // namespace avrprogqt
