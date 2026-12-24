// AvrProgQT - test helpers
#pragma once

#include "core/Language.h"
#include "core/Log.h"

#include <QString>
#include <QStringList>

namespace testutil {

inline QString testsDir()
{
    return QStringLiteral(AVRPROGQT_TESTS_DIR);
}

inline QString dataDir()
{
    return QStringLiteral(AVRPROGQT_SOURCE_DATA_DIR);
}

class LogCollector
{
public:
    LogCollector()
    {
        log.setSink([this](const QString &text, avrprogqt::LogColor) { chunks << text; });
    }

    QString all() const { return chunks.join(QString()); }
    bool contains(const QString &needle) const { return all().contains(needle); }
    void clear() { chunks.clear(); }

    avrprogqt::Log log;
    QStringList chunks;
};

inline bool loadEnglish()
{
    return avrprogqt::Language::instance().load(dataDir() + QStringLiteral("/Languages"),
                                                QStringLiteral("english"));
}

} // namespace testutil
