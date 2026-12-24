// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "EnterTextDialog.h"

#include "core/Language.h"

#include <QDialogButtonBox>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace avrprogqt {

EnterTextDialog::EnterTextDialog(QWidget *parent, const QString &titleKey, const QString &prefillText)
    : QDialog(parent)
{
    setWindowTitle(Language::instance().get(titleKey));
    setModal(true);

    m_text = new QLineEdit(prefillText, this);

    auto *buttons = new QDialogButtonBox(this);
    auto *ok = buttons->addButton(QStringLiteral("_OK"), QDialogButtonBox::AcceptRole);
    auto *cancel = buttons->addButton(QStringLiteral("_CANCEL"), QDialogButtonBox::RejectRole);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_text, &QLineEdit::returnPressed, this, &QDialog::accept);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_text);
    layout->addWidget(buttons);

    Language::instance().apply(this);
    m_text->setFocus();
    m_text->selectAll();
}

QString EnterTextDialog::inputText() const
{
    return m_text->text();
}

} // namespace avrprogqt
