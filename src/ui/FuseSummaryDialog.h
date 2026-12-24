// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QDialog>

class QPlainTextEdit;
class QPushButton;

namespace avrprogqt {

// Non-modal window with the decoded fuse/lock settings of the selected MCU
// (shown after reading/writing fuses or via the "Info" button).
class FuseSummaryDialog : public QDialog
{
    Q_OBJECT
public:
    explicit FuseSummaryDialog(QWidget *parent = nullptr);

    void setSummary(const QString &title, const QString &text);
    QString text() const;

private:
    QPlainTextEdit *m_text = nullptr;
    QPushButton *m_close = nullptr;
};

} // namespace avrprogqt
