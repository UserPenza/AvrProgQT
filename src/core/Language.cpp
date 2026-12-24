// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "Language.h"

#include <QAbstractButton>
#include <QDir>
#include <QFile>
#include <QGroupBox>
#include <QLabel>
#include <QXmlStreamReader>

namespace avrprogqt {

namespace {

QString readText(QXmlStreamReader &xml)
{
    QString text;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isCharacters())
            text += xml.text();
        else if (xml.isEndElement())
            break;
    }
    return text;
}

} // namespace

Language &Language::instance()
{
    static Language lang;
    return lang;
}

void Language::clear()
{
    m_languages.clear();
    m_translations.clear();
    m_currentLanguage.clear();
}

bool Language::load(const QString &langsDir, const QString &language, QString *err)
{
    clear();
    m_currentLanguage = language;

    const QString metaFile = QDir(langsDir).filePath(QStringLiteral("_meta.xml"));
    QFile f(metaFile);
    if (!f.open(QIODevice::ReadOnly)) {
        if (err)
            *err = QStringLiteral("Cannot open %1").arg(metaFile);
        return false;
    }

    {
        QXmlStreamReader xml(&f);
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement() && xml.name() == QLatin1String("x")) {
                const QXmlStreamAttributes a = xml.attributes();
                const QString name = a.value(QLatin1String("name")).toString();
                const QString ename = a.value(QLatin1String("ename")).toString();
                const QString file = a.value(QLatin1String("file")).toString();
                if (!file.isEmpty())
                    m_languages.append(qMakePair(file, QStringLiteral("%1 (%2)").arg(name, ename)));
            }
        }
        if (xml.hasError()) {
            if (err)
                *err = QStringLiteral("%1: %2").arg(metaFile, xml.errorString());
            return false;
        }
    }

    const QString langFile = QDir(langsDir).filePath(language + QStringLiteral(".xml"));
    QFile lf(langFile);
    if (!lf.open(QIODevice::ReadOnly)) {
        if (err)
            *err = QStringLiteral("Cannot open %1").arg(langFile);
        return false;
    }

    QXmlStreamReader xml(&lf);
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != QLatin1String("string"))
            continue;
        const QString key = xml.attributes().value(QLatin1String("name")).toString();
        const QString value = readText(xml);
        if (key.isEmpty())
            continue;
        if (m_translations.contains(key)) {
            if (err)
                *err = QStringLiteral("Duplicate translation key: %1").arg(key);
            return false;
        }
        m_translations.insert(key, value);
    }
    if (xml.hasError()) {
        if (err)
            *err = QStringLiteral("%1: %2").arg(langFile, xml.errorString());
        return false;
    }
    return true;
}

QString Language::get(const QString &key) const
{
    if (!key.startsWith(QLatin1Char('_')))
        return key;
    const auto it = m_translations.constFind(key.mid(1));
    if (it == m_translations.constEnd())
        return key;
    return *it;
}

void Language::apply(QWidget *root) const
{
    if (!root)
        return;

    auto applyKey = [this](QWidget *w, const QString &current, auto setter) {
        QString key = w->property("trKey").toString();
        if (key.isEmpty() && current.startsWith(QLatin1Char('_'))) {
            key = current;
            w->setProperty("trKey", key);
        }
        if (!key.isEmpty())
            setter(get(key));
    };

    const auto widgets = root->findChildren<QWidget *>();
    for (QWidget *w : widgets) {
        if (auto *group = qobject_cast<QGroupBox *>(w)) {
            applyKey(group, group->title(), [group](const QString &t) { group->setTitle(t); });
        } else if (auto *btn = qobject_cast<QAbstractButton *>(w)) {
            applyKey(btn, btn->text(), [btn](const QString &t) { btn->setText(t); });
        } else if (auto *label = qobject_cast<QLabel *>(w)) {
            applyKey(label, label->text(), [label](const QString &t) { label->setText(t); });
        }
    }

    applyKey(root, root->windowTitle(), [root](const QString &t) { root->setWindowTitle(t); });
}

} // namespace avrprogqt
