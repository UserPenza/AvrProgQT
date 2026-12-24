// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "FuseSummaryDialog.h"

#include "core/Language.h"

#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace avrprogqt {

FuseSummaryDialog::FuseSummaryDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("fuseSummaryDialog"));
    setModal(false);
    setWindowTitle(QStringLiteral("Fuses"));
    resize(620, 560);

    auto *root = new QVBoxLayout(this);

    m_text = new QPlainTextEdit(this);
    m_text->setObjectName(QStringLiteral("fuseSummaryText"));
    m_text->setReadOnly(true);
    m_text->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSizeF(mono.pointSizeF() * 1.05);
    m_text->setFont(mono);
    root->addWidget(m_text, 1);

    auto *buttons = new QDialogButtonBox(this);
    m_close = buttons->addButton(QStringLiteral("_CLOSE"), QDialogButtonBox::RejectRole);
    connect(m_close, &QPushButton::clicked, this, &QDialog::hide);
    root->addWidget(buttons);

    Language::instance().apply(this);
}

void FuseSummaryDialog::setSummary(const QString &title, const QString &text)
{
    setWindowTitle(title);
    m_text->setPlainText(text);
    m_text->moveCursor(QTextCursor::Start);
}

QString FuseSummaryDialog::text() const
{
    return m_text->toPlainText();
}

} // namespace avrprogqt
