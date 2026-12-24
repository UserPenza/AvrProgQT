// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "core/AvrdudeConf.h"

#include <QDialog>
#include <QList>
#include <QStringList>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QListWidget;

namespace avrprogqt {

// Port of FormOptions.cs (update check removed).
class OptionsDialog : public QDialog
{
    Q_OBJECT
public:
    struct Data {
        bool toolTips = true;
        bool usePreviousSettings = true;
        QString avrdudeLocation;
        QString avrdudeConfLocation;
        QString avrSizeLocation;
        QString language;
        QStringList hiddenProgrammers;
        QStringList hiddenMCUs;
    };

    OptionsDialog(QWidget *parent, const QList<const Programmer *> &programmers,
                  const QList<const MCU *> &mcus, const Data &initial);

    Data result() const;

    // Finds avrdude.conf next to the selected avrdude binary or in the standard
    // relative locations (../etc/avrdude.conf, ../share/avrdude/avrdude.conf,
    // /etc/avrdude.conf for system binaries). Returns an empty string if none.
    static QString findAdjacentConf(const QString &avrdudePath);

private:
    void browseInto(QLineEdit *edit, const QString &titleKey, const QString &filter);
    void autoFillConfFor(const QString &avrdudePath, bool overwriteExisting);
    void setAllChecked(QListWidget *list, bool checked);
    static QStringList checkedIds(const QListWidget *list);

    bool m_checkAllProg = true;
    bool m_checkAllMcu = true;

    QCheckBox *m_cbToolTips = nullptr;
    QCheckBox *m_cbUsePrev = nullptr;
    QLineEdit *m_txtAvrdude = nullptr;
    QLineEdit *m_txtConf = nullptr;
    QLineEdit *m_txtAvrSize = nullptr;
    QComboBox *m_cmbLanguage = nullptr;
    QListWidget *m_lstProgs = nullptr;
    QListWidget *m_lstMcus = nullptr;
};

} // namespace avrprogqt
