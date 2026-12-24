// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "FuseSelectorDialog.h"

#include "core/FuseBitInfo.h"
#include "core/Language.h"
#include "core/Log.h"
#include "ui/UiHelpers.h"

#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace avrprogqt {

FuseSelectorDialog::FuseSelectorDialog(QWidget *parent, const MCU &mcu, const FusesList &fuses,
                                       const QStringList &fuseValues)
    : QDialog(parent)
{
    setModal(true);
    setWindowTitle(ui::trKey(QStringLiteral("_TITLE_FUSEANDLOCKBITS"),
                             {mcu.desc(), mcu.signature().toUpper()}));

    const bool supported = fuses.contains(mcu.signature());
    const FuseBitNames bitNames = supported ? fuses.get(mcu.signature()) : FusesList::defaultBitNames();

    QStringList values = fuseValues;
    while (values.size() < 4)
        values.append(QStringLiteral("ff"));

    auto *root = new QVBoxLayout(this);

    auto *careful = new QLabel(QStringLiteral("_UNSUPPMCU"), this);
    careful->setVisible(!supported);
    root->addWidget(careful);

    // Fuse bits group: LFUSE, HFUSE, EFUSE
    auto *grpFuses = new QGroupBox(QStringLiteral("_GRP_FUSEBITS"), this);
    auto *fuseLayout = new QVBoxLayout(grpFuses);
    fuseLayout->addWidget(makeRowGroup(grpFuses, QStringLiteral("LFUSE"), m_lf, bitNames.lfd, values.at(0)));
    fuseLayout->addWidget(makeRowGroup(grpFuses, QStringLiteral("HFUSE"), m_hf, bitNames.hfd, values.at(1)));
    fuseLayout->addWidget(makeRowGroup(grpFuses, QStringLiteral("EFUSE"), m_ef, bitNames.efd, values.at(2)));
    root->addWidget(grpFuses);

    // Lock bits group
    auto *grpLock = new QGroupBox(QStringLiteral("_GRP_LOCKBITS"), this);
    auto *lockLayout = new QVBoxLayout(grpLock);
    lockLayout->addWidget(makeRowGroup(grpLock, QStringLiteral("_LOCKBITS"), m_lb, bitNames.lbd, values.at(3)));
    root->addWidget(grpLock);

    auto *buttons = new QDialogButtonBox(this);
    auto *ok = buttons->addButton(QStringLiteral("_OK"), QDialogButtonBox::AcceptRole);
    auto *cancel = buttons->addButton(QStringLiteral("_CANCEL"), QDialogButtonBox::RejectRole);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    root->addWidget(buttons);

    Language::instance().apply(this);

    generateFusesAndLocks();
}

QGroupBox *FuseSelectorDialog::makeRowGroup(QWidget *parent, const QString &title, BitRow &bitRow,
                                            const QStringList &bitNames, const QString &hexValue)
{
    Q_UNUSED(parent);
    auto *box = new QGroupBox(this);
    auto *outer = new QVBoxLayout(box);

    auto *header = new QHBoxLayout();
    auto *titleLabel = new QLabel(title, box);
    QFont f = titleLabel->font();
    f.setBold(true);
    titleLabel->setFont(f);
    bitRow.hexLabel = new QLabel(QStringLiteral("0x00"), box);
    header->addWidget(titleLabel);
    header->addSpacing(12);
    header->addWidget(bitRow.hexLabel);
    header->addStretch();
    outer->addLayout(header);

    auto *grid = new QGridLayout();
    const int value = hex2value(hexValue);
    const QString langId = Language::instance().currentLanguage();
    for (int bit = 7; bit >= 0; --bit) {
        const int col = 7 - bit;
        const QString bitName = bitNames.value(bit);
        auto *name = new QLabel(bitName, box);
        name->setAlignment(Qt::AlignCenter);
        QFont nf = name->font();
        nf.setPointSizeF(nf.pointSizeF() * 0.85);
        name->setFont(nf);

        auto *btn = new QPushButton(box);
        btn->setFixedWidth(34);
        btn->setObjectName(QStringLiteral("fuseBit_%1_%2").arg(title, QString::number(bit)));
        btn->setEnabled(!bitName.isEmpty());
        btn->setText((value & (1 << bit)) ? QStringLiteral("1") : QStringLiteral("0"));

        // Hover help for the fuse/lock bit: detailed, localized, word-wrapped
        // to a compact tooltip (never wider than the application window).
        const QString description = fuseBitTooltip(bitName, langId);
        const QString tip = description.isEmpty() ? bitName : description;
        if (!bitName.isEmpty()) {
            btn->setToolTip(tip);
            name->setToolTip(tip);
        }

        bitRow.names[bit] = name;
        bitRow.buttons[bit] = btn;

        grid->addWidget(name, 0, col);
        grid->addWidget(btn, 1, col);

        connect(btn, &QPushButton::clicked, this, [this, btn]() {
            setBtnState(btn, btn->text() != QLatin1String("1"));
            generateFusesAndLocks();
        });
    }
    outer->addLayout(grid);
    return box;
}

void FuseSelectorDialog::setBtnState(QPushButton *btn, bool state)
{
    btn->setText(state ? QStringLiteral("1") : QStringLiteral("0"));
    if (state && btn->isEnabled()) {
        btn->setStyleSheet(QStringLiteral("background-color: lightgreen;"));
    } else {
        btn->setStyleSheet(QString());
    }
}

void FuseSelectorDialog::generateFusesAndLocks()
{
    auto hexOf = [](const BitRow &row) {
        int v = 0;
        for (int bit = 0; bit < 8; ++bit) {
            if (row.buttons[bit] && row.buttons[bit]->text() == QLatin1String("1"))
                v |= (1 << bit);
        }
        return v;
    };

    const QString lf = value2hex(hexOf(m_lf));
    const QString hf = value2hex(hexOf(m_hf));
    const QString ef = value2hex(hexOf(m_ef));
    const QString lb = value2hex(hexOf(m_lb));

    m_lf.hexLabel->setText(QStringLiteral("0x") + lf);
    m_hf.hexLabel->setText(QStringLiteral("0x") + hf);
    m_ef.hexLabel->setText(QStringLiteral("0x") + ef);
    m_lb.hexLabel->setText(QStringLiteral("0x") + lb);

    m_newFuses = QStringList {lf, hf, ef, lb};
}

int FuseSelectorDialog::hex2value(const QString &hexValue)
{
    bool ok = false;
    const int v = hexValue.toInt(&ok, 16);
    return ok ? v : 0xFF;
}

QString FuseSelectorDialog::value2hex(int value)
{
    return QStringLiteral("%1").arg(value & 0xFF, 2, 16, QLatin1Char('0')).toUpper();
}

} // namespace avrprogqt
