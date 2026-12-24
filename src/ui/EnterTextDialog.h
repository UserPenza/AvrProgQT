// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QDialog>

class QLineEdit;

namespace avrprogqt {

// Port of FormEnterText.cs.
class EnterTextDialog : public QDialog
{
    Q_OBJECT
public:
    EnterTextDialog(QWidget *parent, const QString &titleKey, const QString &prefillText);

    QString inputText() const;

private:
    QLineEdit *m_text = nullptr;
};

} // namespace avrprogqt
