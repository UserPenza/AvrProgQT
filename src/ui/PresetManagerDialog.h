// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "core/PresetData.h"
#include "core/Presets.h"

#include <QDialog>
#include <QString>

class QComboBox;
class QListWidget;

namespace avrprogqt {

class Log;

// Port of FormPresetManager.cs.
class PresetManagerDialog : public QDialog
{
    Q_OBJECT
public:
    PresetManagerDialog(QWidget *parent, Presets &presets, const PresetData &currentSettings, Log &log);

private:
    void reloadUi();
    void reloadExportList();
    void updateSelection(const QString &name);
    QString currentSelectionName() const;
    QString performTextInputDialog(const QString &titleKey, const QString &prefillText);

    void onNew();
    void onDelete();
    void onRename();
    void onOverwrite();
    void onExport();
    void onImport();

    Presets &m_presets;
    PresetData m_currentSettings;
    Log &m_log;

    QComboBox *m_cmbPresets = nullptr;
    QListWidget *m_clbExport = nullptr;
};

} // namespace avrprogqt
