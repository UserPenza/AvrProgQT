// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "PresetManagerDialog.h"

#include "core/Language.h"
#include "core/Log.h"
#include "ui/EnterTextDialog.h"
#include "ui/UiHelpers.h"

#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace avrprogqt {

PresetManagerDialog::PresetManagerDialog(QWidget *parent, Presets &presets,
                                         const PresetData &currentSettings, Log &log)
    : QDialog(parent)
    , m_presets(presets)
    , m_currentSettings(currentSettings)
    , m_log(log)
{
    setModal(true);
    setWindowTitle(QStringLiteral("_TITLE_PRESETMGR"));
    resize(560, 480);

    auto *root = new QVBoxLayout(this);

    auto *topRow = new QHBoxLayout();
    m_cmbPresets = new QComboBox(this);
    topRow->addWidget(m_cmbPresets, 1);

    auto *btnNew = new QPushButton(QStringLiteral("_SAVENEWPRESET"), this);
    auto *btnRename = new QPushButton(QStringLiteral("_RENAME"), this);
    auto *btnOverwrite = new QPushButton(QStringLiteral("_OVERWRITE"), this);
    topRow->addWidget(btnNew);
    topRow->addWidget(btnRename);
    topRow->addWidget(btnOverwrite);
    root->addLayout(topRow);

    auto *grpExport = new QGroupBox(QStringLiteral("_EXPORTIMGPORTDELETE"), this);
    auto *exportLayout = new QVBoxLayout(grpExport);
    m_clbExport = new QListWidget(grpExport);
    exportLayout->addWidget(m_clbExport, 1);
    auto *exportRow = new QHBoxLayout();
    auto *btnExport = new QPushButton(QStringLiteral("_EXPORT"), grpExport);
    auto *btnImport = new QPushButton(QStringLiteral("_IMPORT"), grpExport);
    auto *btnDelete = new QPushButton(QStringLiteral("_DELETE"), grpExport);
    exportRow->addWidget(btnExport);
    exportRow->addWidget(btnImport);
    exportRow->addWidget(btnDelete);
    exportRow->addStretch();
    exportLayout->addLayout(exportRow);
    root->addWidget(grpExport, 1);

    auto *buttons = new QDialogButtonBox(this);
    auto *close = buttons->addButton(QStringLiteral("_CLOSE"), QDialogButtonBox::RejectRole);
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    root->addWidget(buttons);

    connect(btnNew, &QPushButton::clicked, this, &PresetManagerDialog::onNew);
    connect(btnDelete, &QPushButton::clicked, this, &PresetManagerDialog::onDelete);
    connect(btnRename, &QPushButton::clicked, this, &PresetManagerDialog::onRename);
    connect(btnOverwrite, &QPushButton::clicked, this, &PresetManagerDialog::onOverwrite);
    connect(btnExport, &QPushButton::clicked, this, &PresetManagerDialog::onExport);
    connect(btnImport, &QPushButton::clicked, this, &PresetManagerDialog::onImport);

    Language::instance().apply(this);
    reloadUi();
}

void PresetManagerDialog::reloadUi()
{
    const QString selected = currentSelectionName();

    m_cmbPresets->blockSignals(true);
    m_cmbPresets->clear();
    for (const PresetData &p : m_presets.items())
        m_cmbPresets->addItem(p.name, p.name);
    updateSelection(selected);
    m_cmbPresets->blockSignals(false);

    reloadExportList();
}

void PresetManagerDialog::reloadExportList()
{
    m_clbExport->clear();
    for (const PresetData &p : m_presets.items()) {
        auto *item = new QListWidgetItem(p.name);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        m_clbExport->addItem(item);
    }
}

void PresetManagerDialog::updateSelection(const QString &name)
{
    if (name.isEmpty())
        return;
    const int idx = m_cmbPresets->findData(name);
    if (idx >= 0)
        m_cmbPresets->setCurrentIndex(idx);
}

QString PresetManagerDialog::currentSelectionName() const
{
    return m_cmbPresets->currentIndex() >= 0 ? m_cmbPresets->currentData().toString() : QString();
}

QString PresetManagerDialog::performTextInputDialog(const QString &titleKey, const QString &prefillText)
{
    EnterTextDialog dlg(this, titleKey, prefillText);
    if (dlg.exec() == QDialog::Accepted)
        return dlg.inputText();
    return QString(); // null in C#
}

void PresetManagerDialog::onNew()
{
    QString name;
    while (true) {
        EnterTextDialog dlg(this, QStringLiteral("_NEWPRESETNAME"), QString());
        if (dlg.exec() != QDialog::Accepted)
            return;
        name = dlg.inputText();
        if (name.isEmpty())
            continue;
        if (name == QLatin1String("Default")) {
            ui::messageNotice(this, QStringLiteral("_CANTUSEDEFAULT"));
            continue;
        }
        const PresetData *existing = m_presets.findByName(name);
        if (existing) {
            if (!ui::messageConfirm(this, QStringLiteral("_OVERWRITEPRESET"), {name}))
                continue;
            m_presets.removeByName(existing->name);
        }
        break;
    }

    PresetData newPreset = m_currentSettings;
    newPreset.name = name;
    m_presets.add(newPreset);

    QString err;
    if (!m_presets.save(&err))
        ui::messageErrorRaw(this, ui::trKey(QStringLiteral("_XMLWRITEERROR"), {QStringLiteral("presets"), err}));

    updateSelection(name);
    reloadUi();
}

void PresetManagerDialog::onDelete()
{
    QStringList toDelete;
    for (int i = 0; i < m_clbExport->count(); ++i) {
        const QListWidgetItem *item = m_clbExport->item(i);
        if (item->checkState() == Qt::Checked && item->text() != QLatin1String("Default"))
            toDelete.append(item->text());
    }
    if (toDelete.isEmpty())
        return;

    if (!ui::messageConfirm(this, QStringLiteral("_DELETEPRESETS"), {QString::number(toDelete.size())}))
        return;

    for (const QString &name : toDelete)
        m_presets.removeByName(name);
    QString err;
    if (!m_presets.save(&err))
        ui::messageErrorRaw(this, ui::trKey(QStringLiteral("_XMLWRITEERROR"), {QStringLiteral("presets"), err}));
    reloadUi();
}

void PresetManagerDialog::onRename()
{
    const QString selectedName = currentSelectionName();
    if (selectedName.isEmpty())
        return;
    PresetData *selectedPreset = m_presets.findByName(selectedName);
    if (!selectedPreset)
        return;

    QString name;
    while (true) {
        EnterTextDialog dlg(this, QStringLiteral("_NEWPRESETNAME"), selectedPreset->name);
        if (dlg.exec() != QDialog::Accepted)
            return;
        name = dlg.inputText();
        if (name == selectedPreset->name)
            return;
        if (name.isEmpty())
            continue;
        if (name == QLatin1String("Default")) {
            ui::messageNotice(this, QStringLiteral("_CANTUSEDEFAULT"));
            continue;
        }
        PresetData *p = m_presets.findByName(name);
        if (p) {
            if (!ui::messageConfirm(this, QStringLiteral("_PRESETALREADYEXISTS")))
                continue;
            m_presets.removeByName(p->name);
            selectedPreset = m_presets.findByName(selectedName);
            if (!selectedPreset)
                return;
        }
        break;
    }

    selectedPreset->name = name;
    QString err;
    if (!m_presets.save(&err))
        ui::messageErrorRaw(this, ui::trKey(QStringLiteral("_XMLWRITEERROR"), {QStringLiteral("presets"), err}));
    reloadUi();
    updateSelection(name);
}

void PresetManagerDialog::onOverwrite()
{
    const QString selectedName = currentSelectionName();
    if (selectedName.isEmpty())
        return;
    PresetData *selectedPreset = m_presets.findByName(selectedName);
    if (!selectedPreset)
        return;

    if (selectedName == QLatin1String("Default")) {
        ui::messageNotice(this, QStringLiteral("_CANTOVERWRITEDEFAULT"));
        return;
    }
    if (!ui::messageConfirm(this, QStringLiteral("_PRESETOVERWRITE"), {selectedName}))
        return;

    const QString name = selectedPreset->name;
    *selectedPreset = m_currentSettings;
    selectedPreset->name = name;

    QString err;
    if (!m_presets.save(&err))
        ui::messageErrorRaw(this, ui::trKey(QStringLiteral("_XMLWRITEERROR"), {QStringLiteral("presets"), err}));

    updateSelection(name);
    reloadUi();
}

void PresetManagerDialog::onExport()
{
    const QString all = Language::instance().get(QStringLiteral("_BROWSE_FILTER_ALL"));
    const QString xml = Language::instance().get(QStringLiteral("_BROWSE_FILTER_XML"));
    const QString filter = xml + QStringLiteral("|*.xml|") + all + QStringLiteral("|*.*");
    const QString path = QFileDialog::getSaveFileName(
        this, Language::instance().get(QStringLiteral("_SAVEDIALOG_EXPORT")), QStringLiteral("presets.xml"),
        filter);
    if (path.isEmpty())
        return;

    Presets exportPresets(path);
    for (int i = 0; i < m_clbExport->count(); ++i) {
        const QListWidgetItem *item = m_clbExport->item(i);
        if (item->checkState() != Qt::Checked)
            continue;
        const PresetData *p = m_presets.findByName(item->text());
        if (p) {
            exportPresets.add(*p);
            m_log.writeLine(QStringLiteral("_EXPORTINGPRESETS"), {p->name});
        }
    }

    QString err;
    if (!exportPresets.save(&err))
        ui::messageErrorRaw(this, ui::trKey(QStringLiteral("_XMLWRITEERROR"), {QStringLiteral("presets"), err}));
    m_log.writeLine(QStringLiteral("_EXPORTCOMPLETE"));
}

void PresetManagerDialog::onImport()
{
    const QString all = Language::instance().get(QStringLiteral("_BROWSE_FILTER_ALL"));
    const QString xml = Language::instance().get(QStringLiteral("_BROWSE_FILTER_XML"));
    const QString filter = xml + QStringLiteral("|*.xml|") + all + QStringLiteral("|*.*");
    const QString path =
        QFileDialog::getOpenFileName(this, Language::instance().get(QStringLiteral("_OPENDIALOG_IMPORT")),
                                     QString(), filter);
    if (path.isEmpty())
        return;

    Presets imported(path);
    QString err;
    if (!imported.load(&err)) {
        ui::messageErrorRaw(this, QStringLiteral("An error occurred trying to load presets:\n") + err);
        return;
    }

    for (const PresetData &newPresetIn : imported.items()) {
        PresetData newPreset = newPresetIn;
        m_log.writeLine(QStringLiteral("_IMPORTINGPRESETS"), {newPreset.name});

        if (m_presets.findByName(newPreset.name)) {
            const QString oldName = newPreset.name;
            newPreset.name = QStringLiteral("%1 %2")
                                 .arg(oldName, QStringLiteral("%1")
                                                   .arg(QDateTime::currentMSecsSinceEpoch(), 16, 16,
                                                        QLatin1Char('0'))
                                                   .toUpper());
            m_log.warning(QStringLiteral("_IMPORTALREADYEXISTS"), {oldName, newPreset.name});
        }
        m_presets.add(newPreset);
    }

    if (!m_presets.save(&err))
        ui::messageErrorRaw(this, ui::trKey(QStringLiteral("_XMLWRITEERROR"), {QStringLiteral("presets"), err}));
    reloadUi();
    m_log.writeLine(QStringLiteral("_IMPORTCOMPLETE"));
}

} // namespace avrprogqt
