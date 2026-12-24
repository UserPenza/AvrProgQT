// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "AvrdudeConf.h"
#include "Fuses.h"

#include <QList>
#include <QString>

namespace avrprogqt {

struct FuseSafetyIssue {
    QString bitName;    // e.g. "RSTDISBL", "SPIEN", "DWEN", "LB1/LB2"
    QString messageKey; // translation key describing the consequence
};

// Checks fuse/lock values that are about to be programmed for dangerous bits
// (RSTDISBL, SPIEN, DWEN, lock bits LB1/LB2). Only values that will really be
// written are checked: fuses are only considered when checkFuses is true and the
// MCU has the corresponding fuse memory; lock bits when checkLock is true.
QList<FuseSafetyIssue> checkFuseSafety(const FusesList &fuses, const MCU &mcu, bool checkFuses,
                                       bool checkLock, const QString &lfuse, const QString &hfuse,
                                       const QString &efuse, const QString &lock);

} // namespace avrprogqt
