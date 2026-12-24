// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include <QWidget>

namespace avrprogqt {

// Port of the flash/EEPROM usage bars (memoryUsageBar in Form1.cs).
class UsageBar : public QWidget
{
    Q_OBJECT
public:
    explicit UsageBar(QWidget *parent = nullptr);

    void setUsage(int fileSize, int availableSpace, int invalidValue);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_fileSize = -1;
    int m_available = 0;
    int m_invalid = -1;
};

} // namespace avrprogqt
