// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QString>

namespace avrprogqt {

// Short one-line description: "NAME — short title" (localized: Russian for
// "russian"/"ukraine", English otherwise). Empty for unknown bit names.
QString fuseBitDescription(const QString &bitName, const QString &languageId);

// Detailed help for a fuse/lock bit: title line + explanation of the bit value
// (0 = programmed / 1 = unprogrammed) and, for multi-bit fields (BODLEVEL,
// CKSEL, SUT, BOOTSZ, LB, BLB), the meaning of the bit combinations.
// Multiple lines separated by '\n'; empty for unknown bit names.
QString fuseBitHelp(const QString &bitName, const QString &languageId);

// Detailed help word-wrapped into lines of at most maxChars characters, so the
// tooltip stays compact and never wider than the application window.
QString fuseBitTooltip(const QString &bitName, const QString &languageId, int maxChars = 50);

} // namespace avrprogqt
