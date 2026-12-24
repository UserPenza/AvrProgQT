// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "AboutDialog.h"

#include "core/Language.h"
#include "core/Version.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace avrprogqt {

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("_ABOUT"));
    setModal(true);

    m_about = new QLabel(this);
    m_about->setWordWrap(true);
    m_about->setText(QStringLiteral("%1\nVersion %2\nAuthor: serj58penza\n\n"
                                    "Port of AVRDUDESS 2.20\n"
                                    "Copyright (C) 2013-2024 Zak Kemble\n"
                                    "Copyright (C) 2026 AvrProgQT contributors\n"
                                    "GNU General Public License v3")
                         .arg(QLatin1String(kAppName), QLatin1String(kAppVersion)));

    auto *home = new QLabel(QStringLiteral("<a href=\"https://zakkemble.net\">https://zakkemble.net</a>"), this);
    home->setOpenExternalLinks(true);
    auto *repo = new QLabel(
        QStringLiteral("<a href=\"https://github.com/ZakKemble/AVRDUDESS\">"
                       "https://github.com/ZakKemble/AVRDUDESS</a>"),
        this);
    repo->setOpenExternalLinks(true);

    auto *buttons = new QDialogButtonBox(this);
    auto *ok = buttons->addButton(QStringLiteral("_OK"), QDialogButtonBox::AcceptRole);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_about);
    layout->addWidget(home);
    layout->addWidget(repo);
    layout->addWidget(buttons);

    Language::instance().apply(this);
}

} // namespace avrprogqt
