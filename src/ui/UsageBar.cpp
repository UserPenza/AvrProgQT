// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "UsageBar.h"

#include <QLinearGradient>
#include <QPainter>

namespace avrprogqt {

UsageBar::UsageBar(QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(5);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void UsageBar::setUsage(int fileSize, int availableSpace, int invalidValue)
{
    m_fileSize = fileSize;
    m_available = availableSpace;
    m_invalid = invalidValue;
    update();
}

void UsageBar::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 0));

    const bool outOfSpace = m_fileSize > m_available;
    int usageWidth = 0;

    if (outOfSpace)
        usageWidth = width();
    else if (m_available > 0 && m_fileSize != m_invalid)
        usageWidth = static_cast<int>(width() * (static_cast<double>(m_fileSize) / m_available));
    else
        usageWidth = 0;

    if (usageWidth <= 0)
        return;

    if (outOfSpace) {
        p.fillRect(QRect(0, 0, usageWidth, height()), QColor(0xFF, 0x00, 0x00));
        return;
    }

    QLinearGradient grad(0, 0, usageWidth, 0);
    grad.setColorAt(0.0, QColor(0x00, 0x80, 0xFF));
    grad.setColorAt(1.0, QColor(0x00, 0xC0, 0xFF));
    p.fillRect(QRect(0, 0, usageWidth, height()), grad);
}

} // namespace avrprogqt
