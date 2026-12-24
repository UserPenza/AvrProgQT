// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "OptionsDialog.h"

#include "core/Language.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace avrprogqt {

namespace {

QPushButton *makeBrowseButton(QWidget *parent)
{
    auto *btn = new QPushButton(QStringLiteral("..."), parent);
    btn->setFixedWidth(32);
    return btn;
}

} // namespace

OptionsDialog::OptionsDialog(QWidget *parent, const QList<const Programmer *> &programmers,
                             const QList<const MCU *> &mcus, const Data &initial)
    : QDialog(parent)
{
    setModal(true);
    setWindowTitle(QStringLiteral("_TITLE_OPTIONS"));
    resize(760, 620);

    auto *root = new QVBoxLayout(this);

    // --- File locations ---
    auto *grpFiles = new QGroupBox(QStringLiteral("_GRP_FILELOCATIONS"), this);
    auto *filesGrid = new QGridLayout(grpFiles);

    filesGrid->addWidget(new QLabel(QStringLiteral("avrdude"), grpFiles), 0, 0);
    m_txtAvrdude = new QLineEdit(initial.avrdudeLocation, grpFiles);
    filesGrid->addWidget(m_txtAvrdude, 0, 1);
    auto *btnAvrdude = makeBrowseButton(grpFiles);
    filesGrid->addWidget(btnAvrdude, 0, 2);

    filesGrid->addWidget(new QLabel(QStringLiteral("avrdude.conf"), grpFiles), 1, 0);
    m_txtConf = new QLineEdit(initial.avrdudeConfLocation, grpFiles);
    filesGrid->addWidget(m_txtConf, 1, 1);
    auto *btnConf = makeBrowseButton(grpFiles);
    filesGrid->addWidget(btnConf, 1, 2);

    filesGrid->addWidget(new QLabel(QStringLiteral("avr-size"), grpFiles), 2, 0);
    m_txtAvrSize = new QLineEdit(initial.avrSizeLocation, grpFiles);
    filesGrid->addWidget(m_txtAvrSize, 2, 1);
    auto *btnAvrSize = makeBrowseButton(grpFiles);
    filesGrid->addWidget(btnAvrSize, 2, 2);

    auto *btnClearPaths = new QPushButton(QStringLiteral("_CLEARPATHS"), grpFiles);
    btnClearPaths->setObjectName(QStringLiteral("btnClearPaths"));
    filesGrid->addWidget(btnClearPaths, 3, 0, 1, 3);
    connect(btnClearPaths, &QPushButton::clicked, this, [this]() {
        m_txtAvrdude->clear();
        m_txtConf->clear();
        m_txtAvrSize->clear();
    });

    root->addWidget(grpFiles);

    // --- Other ---
    auto *grpOther = new QGroupBox(QStringLiteral("_GRP_OTHER"), this);
    auto *otherLayout = new QVBoxLayout(grpOther);
    m_cbToolTips = new QCheckBox(QStringLiteral("_SHOWTOOLTIPS"), grpOther);
    m_cbToolTips->setChecked(initial.toolTips);
    m_cbUsePrev = new QCheckBox(QStringLiteral("_USEPREVSETTINGS"), grpOther);
    m_cbUsePrev->setChecked(initial.usePreviousSettings);

    auto *langRow = new QHBoxLayout();
    langRow->addWidget(new QLabel(QStringLiteral("_LANGUAGE"), grpOther));
    m_cmbLanguage = new QComboBox(grpOther);
    const auto &langs = Language::instance().languages();
    for (const auto &l : langs)
        m_cmbLanguage->addItem(l.second, l.first);
    const int langIdx = m_cmbLanguage->findData(initial.language);
    if (langIdx >= 0)
        m_cmbLanguage->setCurrentIndex(langIdx);
    langRow->addWidget(m_cmbLanguage, 1);
    otherLayout->addWidget(m_cbToolTips);
    otherLayout->addWidget(m_cbUsePrev);
    otherLayout->addLayout(langRow);
    root->addWidget(grpOther);

    // --- Hide programmers / MCUs ---
    auto *listsRow = new QHBoxLayout();

    auto *grpProgs = new QGroupBox(QStringLiteral("_GRP_HIDEPROGS"), this);
    auto *progsLayout = new QVBoxLayout(grpProgs);
    auto *btnAllProgs = new QPushButton(QStringLiteral("_CHK_UNCHK_ALL"), grpProgs);
    progsLayout->addWidget(btnAllProgs);
    m_lstProgs = new QListWidget(grpProgs);
    m_lstProgs->setUniformItemSizes(true);
    for (const Programmer *p : programmers) {
        auto *item = new QListWidgetItem(QStringLiteral("%1 . . . (%2)").arg(p->id, p->desc()));
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(initial.hiddenProgrammers.contains(p->id) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, p->id);
        item->setToolTip(item->text());
        m_lstProgs->addItem(item);
    }
    progsLayout->addWidget(m_lstProgs);
    listsRow->addWidget(grpProgs, 1);

    auto *grpMcus = new QGroupBox(QStringLiteral("_GRP_HIDEMCUS"), this);
    auto *mcusLayout = new QVBoxLayout(grpMcus);
    auto *btnAllMcus = new QPushButton(QStringLiteral("_CHK_UNCHK_ALL"), grpMcus);
    mcusLayout->addWidget(btnAllMcus);
    m_lstMcus = new QListWidget(grpMcus);
    m_lstMcus->setUniformItemSizes(true);
    for (const MCU *m : mcus) {
        auto *item = new QListWidgetItem(QStringLiteral("%1 (%2)").arg(m->desc(), m->id));
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(initial.hiddenMCUs.contains(m->id) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, m->id);
        item->setToolTip(item->text());
        m_lstMcus->addItem(item);
    }
    mcusLayout->addWidget(m_lstMcus);
    listsRow->addWidget(grpMcus, 1);

    root->addLayout(listsRow, 1);

    // --- Buttons ---
    auto *buttons = new QDialogButtonBox(this);
    auto *ok = buttons->addButton(QStringLiteral("_OK"), QDialogButtonBox::AcceptRole);
    auto *cancel = buttons->addButton(QStringLiteral("_CANCEL"), QDialogButtonBox::RejectRole);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    root->addWidget(buttons);

    // First click should check all if less than half are checked, otherwise uncheck all
    const int checkedProgs = initial.hiddenProgrammers.isEmpty()
                                 ? 0
                                 : [&]() {
                                       int n = 0;
                                       for (int i = 0; i < m_lstProgs->count(); ++i)
                                           if (m_lstProgs->item(i)->checkState() == Qt::Checked)
                                               ++n;
                                       return n;
                                   }();
    const int checkedMcus = initial.hiddenMCUs.isEmpty()
                                ? 0
                                : [&]() {
                                      int n = 0;
                                      for (int i = 0; i < m_lstMcus->count(); ++i)
                                          if (m_lstMcus->item(i)->checkState() == Qt::Checked)
                                              ++n;
                                      return n;
                                  }();
    m_checkAllProg = checkedProgs < (m_lstProgs->count() / 2);
    m_checkAllMcu = checkedMcus < (m_lstMcus->count() / 2);

    connect(btnAllProgs, &QPushButton::clicked, this, [this]() {
        setAllChecked(m_lstProgs, m_checkAllProg);
        m_checkAllProg = !m_checkAllProg;
    });
    connect(btnAllMcus, &QPushButton::clicked, this, [this]() {
        setAllChecked(m_lstMcus, m_checkAllMcu);
        m_checkAllMcu = !m_checkAllMcu;
    });

    connect(btnAvrdude, &QPushButton::clicked, this, [this]() {
        const QString before = m_txtAvrdude->text();
        browseInto(m_txtAvrdude, QStringLiteral("_AVRDUDE_LOCATION"), QString());
        if (m_txtAvrdude->text() != before)
            autoFillConfFor(m_txtAvrdude->text(), true);
    });
    connect(m_txtAvrdude, &QLineEdit::editingFinished, this, [this]() {
        autoFillConfFor(m_txtAvrdude->text(), false);
    });
    connect(btnConf, &QPushButton::clicked, this, [this]() {
        const QString all = Language::instance().get(QStringLiteral("_BROWSE_FILTER_ALL"));
        browseInto(m_txtConf, QStringLiteral("_AVRDUDECONF_LOCATION"),
                   QStringLiteral("conf (*.conf)|") + all);
    });
    connect(btnAvrSize, &QPushButton::clicked, this, [this]() {
        browseInto(m_txtAvrSize, QStringLiteral("_AVRSIZE_LOCATION"), QString());
    });

    Language::instance().apply(this);
}

void OptionsDialog::browseInto(QLineEdit *edit, const QString &titleKey, const QString &filter)
{
    QString dir;
    QString name;
    if (!edit->text().isEmpty()) {
        const QFileInfo fi(edit->text());
        name = fi.fileName();
        dir = fi.absolutePath();
    }
    const QString path = QFileDialog::getOpenFileName(this, Language::instance().get(titleKey), dir,
                                                      filter.isEmpty() ? QString() : filter);
    if (!path.isEmpty())
        edit->setText(path);
}

QString OptionsDialog::findAdjacentConf(const QString &avrdudePath)
{
    if (avrdudePath.trimmed().isEmpty())
        return {};

    const QFileInfo fi(avrdudePath.trimmed());
    const QDir dir = fi.absoluteDir();
    const QString absDir = dir.absolutePath();

    QStringList candidates {
        dir.filePath(QStringLiteral("avrdude.conf")),
        QDir::cleanPath(dir.filePath(QStringLiteral("../etc/avrdude.conf"))),
        QDir::cleanPath(dir.filePath(QStringLiteral("../share/avrdude/avrdude.conf"))),
    };
    if (absDir == QLatin1String("/usr/bin") || absDir == QLatin1String("/bin")
        || absDir == QLatin1String("/usr/local/bin") || absDir == QLatin1String("/sbin"))
        candidates << QStringLiteral("/etc/avrdude.conf");

    for (const QString &c : candidates) {
        if (QFileInfo(c).isFile())
            return QDir::cleanPath(c);
    }
    return {};
}

void OptionsDialog::autoFillConfFor(const QString &avrdudePath, bool overwriteExisting)
{
    if (avrdudePath.trimmed().isEmpty())
        return;
    const QString conf = findAdjacentConf(avrdudePath);
    if (conf.isEmpty())
        return;
    const QString current = m_txtConf->text().trimmed();
    if (overwriteExisting || current.isEmpty() || !QFileInfo(current).isFile())
        m_txtConf->setText(conf);
}

void OptionsDialog::setAllChecked(QListWidget *list, bool checked)
{
    for (int i = 0; i < list->count(); ++i)
        list->item(i)->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}

QStringList OptionsDialog::checkedIds(const QListWidget *list)
{
    QStringList ids;
    for (int i = 0; i < list->count(); ++i) {
        const QListWidgetItem *item = list->item(i);
        if (item->checkState() == Qt::Checked)
            ids.append(item->data(Qt::UserRole).toString());
    }
    return ids;
}

OptionsDialog::Data OptionsDialog::result() const
{
    Data d;
    d.toolTips = m_cbToolTips->isChecked();
    d.usePreviousSettings = m_cbUsePrev->isChecked();
    d.avrdudeLocation = m_txtAvrdude->text();
    d.avrdudeConfLocation = m_txtConf->text();
    d.avrSizeLocation = m_txtAvrSize->text();
    d.language = m_cmbLanguage->currentData().toString();
    d.hiddenProgrammers = checkedIds(m_lstProgs);
    d.hiddenMCUs = checkedIds(m_lstMcus);
    return d;
}

} // namespace avrprogqt
