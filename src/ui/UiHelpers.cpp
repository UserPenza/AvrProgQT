// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "UiHelpers.h"

#include "core/Language.h"
#include "core/Log.h"

#include <QMessageBox>
#include <QPushButton>

namespace avrprogqt::ui {

QString trKey(const QString &key, const QStringList &args)
{
    return Log::format(Language::instance().get(key), args);
}

void messageError(QWidget *parent, const QString &key, const QStringList &args)
{
    const Language &lang = Language::instance();
    QMessageBox::critical(parent, lang.get(QStringLiteral("_ERROR")), trKey(key, args));
}

void messageWarning(QWidget *parent, const QString &key, const QStringList &args)
{
    const Language &lang = Language::instance();
    QMessageBox::warning(parent, lang.get(QStringLiteral("_WARNING")), trKey(key, args));
}

void messageNotice(QWidget *parent, const QString &key, const QStringList &args)
{
    const Language &lang = Language::instance();
    QMessageBox::information(parent, lang.get(QStringLiteral("_NOTICE")), trKey(key, args));
}

bool messageConfirm(QWidget *parent, const QString &key, const QStringList &args)
{
    const Language &lang = Language::instance();
    QMessageBox box(QMessageBox::Warning, lang.get(QStringLiteral("_CONFIRM")), trKey(key, args),
                    QMessageBox::Ok | QMessageBox::Cancel, parent);
    box.setDefaultButton(QMessageBox::Cancel);
    return box.exec() == QMessageBox::Ok;
}

bool messageConfirmText(QWidget *parent, const QString &titleKey, const QString &text)
{
    const Language &lang = Language::instance();
    QMessageBox box(parent);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(lang.get(titleKey));
    box.setText(text);
    QPushButton *yes = box.addButton(lang.get(QStringLiteral("_YES")), QMessageBox::AcceptRole);
    QPushButton *cancel = box.addButton(lang.get(QStringLiteral("_CANCEL")), QMessageBox::RejectRole);
    box.setDefaultButton(cancel);
    box.setEscapeButton(cancel);
    box.exec();
    return box.clickedButton() == yes;
}

void messageErrorRaw(QWidget *parent, const QString &text)
{
    const Language &lang = Language::instance();
    QMessageBox::critical(parent, lang.get(QStringLiteral("_ERROR")), text);
}

} // namespace avrprogqt::ui
