// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QString>
#include <QStringList>
#include <QWidget>

namespace avrprogqt::ui {

// Ports of MsgBox.error / warning / notice / confirm.
void messageError(QWidget *parent, const QString &key, const QStringList &args = {});
void messageWarning(QWidget *parent, const QString &key, const QStringList &args = {});
void messageNotice(QWidget *parent, const QString &key, const QStringList &args = {});
bool messageConfirm(QWidget *parent, const QString &key, const QStringList &args = {});

// Confirmation dialog with an explicit text and "Yes"/"Cancel" buttons.
// Returns true when "Yes" was clicked.
bool messageConfirmText(QWidget *parent, const QString &titleKey, const QString &text);

// Raw (already formatted, non-translated) message box, as used for XML errors.
void messageErrorRaw(QWidget *parent, const QString &text);

// Compose translated string with {0}, {1} substitution.
QString trKey(const QString &key, const QStringList &args = {});

} // namespace avrprogqt::ui
