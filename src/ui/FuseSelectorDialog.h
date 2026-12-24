// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "core/AvrdudeConf.h"
#include "core/Fuses.h"

#include <QDialog>
#include <QStringList>

class QGroupBox;
class QLabel;
class QPushButton;

namespace avrprogqt {

// Port of FormFuseSelector.cs.
class FuseSelectorDialog : public QDialog
{
    Q_OBJECT
public:
    FuseSelectorDialog(QWidget *parent, const MCU &mcu, const FusesList &fuses,
                       const QStringList &fuseValues);

    // Four 2-char uppercase hex strings: lfuse, hfuse, efuse, lock bits.
    QStringList newFuses() const { return m_newFuses; }

private:
    struct BitRow {
        QPushButton *buttons[8] = {};
        QLabel *names[8] = {};
        QLabel *hexLabel = nullptr;
    };

    QGroupBox *makeRowGroup(QWidget *parent, const QString &title, BitRow &bitRow,
                            const QStringList &bitNames, const QString &hexValue);
    void setBtnState(QPushButton *btn, bool state);
    void generateFusesAndLocks();

    BitRow m_lf;
    BitRow m_hf;
    BitRow m_ef;
    BitRow m_lb;
    QStringList m_newFuses;

    static int hex2value(const QString &hexValue);
    static QString value2hex(int value);
};

} // namespace avrprogqt
