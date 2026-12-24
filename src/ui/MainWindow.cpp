// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#include "MainWindow.h"

#include "core/Language.h"
#include "core/FuseDecoder.h"
#include "core/FuseSafety.h"
#include "core/Log.h"
#include "core/Paths.h"
#include "core/Version.h"
#include "ui/AboutDialog.h"
#include "ui/FuseSelectorDialog.h"
#include "ui/FuseSummaryDialog.h"
#include "ui/OptionsDialog.h"
#include "ui/PresetManagerDialog.h"
#include "ui/UiHelpers.h"
#include "ui/UsageBar.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGridLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpressionValidator>
#include <QScreen>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTextCursor>
#include <QUrl>
#include <QVBoxLayout>

#include <cstdio>

namespace avrprogqt {

namespace {

// QComboBox that refreshes the port list when its popup is about to open.
class PortComboBox : public QComboBox
{
public:
    explicit PortComboBox(QWidget *parent = nullptr)
        : QComboBox(parent)
    {
        setEditable(true);
        setInsertPolicy(QComboBox::NoInsert);
    }
    std::function<void()> onShowPopup;

    void showPopup() override
    {
        if (onShowPopup)
            onShowPopup();
        QComboBox::showPopup();
    }
};

QColor colorFor(LogColor c)
{
    switch (c) {
    case LogColor::Error:
        return QColor(0xFF, 0x6B, 0x6B);
    case LogColor::Warning:
        return QColor(0xE5, 0xC0, 0x7B);
    case LogColor::Success:
        return QColor(0x7E, 0xC8, 0x7E);
    case LogColor::Aqua:
        return QColor(0x66, 0xD9, 0xEF);
    case LogColor::Pink:
        return QColor(0xFF, 0x79, 0xC6);
    case LogColor::Normal:
        break;
    }
    return QColor(0xD6, 0xD6, 0xD6);
}

QString makeFilters(const QList<QPair<QString, QString>> &pairs)
{
    QStringList parts;
    for (const auto &p : pairs)
        parts << QStringLiteral("%1 (%2)").arg(p.first, p.second);
    return parts.join(QStringLiteral(";;"));
}

} // namespace

const QVector<MainWindow::FileFormat> &MainWindow::fileFormats()
{
    static const QVector<FileFormat> formats {
        {QStringLiteral("a"), QStringLiteral("_FILEFMT_AUTO")},
        {QStringLiteral("i"), QStringLiteral("_FILEFMT_HEX")},
        {QStringLiteral("s"), QStringLiteral("_FILEFMT_SREC")},
        {QStringLiteral("r"), QStringLiteral("_FILEFMT_BIN")},
        {QStringLiteral("d"), QStringLiteral("_FILEFMT_DECR")},
        {QStringLiteral("h"), QStringLiteral("_FILEFMT_HEXR")},
        {QStringLiteral("b"), QStringLiteral("_FILEFMT_BINR")},
    };
    return formats;
}

const QVector<MainWindow::UsbAspFreq> &MainWindow::usbAspFreqs()
{
    static const QVector<UsbAspFreq> freqs {
        {QStringLiteral("Default (375 KHz)"), QString(), 0},
        {QStringLiteral("1.5 MHz (0.66)"), QStringLiteral("0.66"), 1500000},
        {QStringLiteral("750 KHz (1.33)"), QStringLiteral("1.33"), 750000},
        {QStringLiteral("375 KHz (2.66)"), QStringLiteral("2.66"), 375000},
        {QStringLiteral("187.5 KHz (5.33)"), QStringLiteral("5.33"), 187500},
        {QStringLiteral("93.75 KHz (10.66)"), QStringLiteral("10.66"), 93750},
        {QStringLiteral("32 KHz (31.25)"), QStringLiteral("31.25"), 32000},
        {QStringLiteral("16 KHz (62.5)"), QStringLiteral("62.5"), 16000},
        {QStringLiteral("8 KHz (125)"), QStringLiteral("125"), 8000},
        {QStringLiteral("4 KHz (250)"), QStringLiteral("250"), 4000},
        {QStringLiteral("2 KHz (500)"), QStringLiteral("500"), 2000},
        {QStringLiteral("1 KHz (1000)"), QStringLiteral("1000"), 1000},
        {QStringLiteral("500 Hz (2000)"), QStringLiteral("2000"), 500},
    };
    return freqs;
}

MainWindow::MainWindow(Log &log, Settings &settings, const QString &presetToLoad, bool echoLogToStdout,
                       QWidget *parent)
    : QMainWindow(parent)
    , m_log(log)
    , m_settings(settings)
    , m_echoLog(echoLogToStdout)
    , m_avrdude(log, this)
    , m_avrsize(log)
    , m_presetToLoad(presetToLoad)
{
    setWindowTitle(QStringLiteral("%1 %2").arg(QLatin1String(kAppName), QLatin1String(kAppVersion)));
    resize(1000, 780);

    buildUi();

    // Object names for automated UI tests.
    m_cmbPresets->setObjectName(QStringLiteral("cmbPresets"));
    m_btnPresetMgr->setObjectName(QStringLiteral("btnPresetMgr"));
    m_btnOptions->setObjectName(QStringLiteral("btnOptions"));
    m_btnAbout->setObjectName(QStringLiteral("btnAbout"));
    m_cmbProg->setObjectName(QStringLiteral("cmbProg"));
    m_cmbMcu->setObjectName(QStringLiteral("cmbMcu"));
    m_cmbPort->setObjectName(QStringLiteral("cmbPort"));
    m_txtBaudRate->setObjectName(QStringLiteral("txtBaudRate"));
    m_txtBitClock->setObjectName(QStringLiteral("txtBitClock"));
    m_cmbUsbAspFreq->setObjectName(QStringLiteral("cmbUsbAspFreq"));
    m_btnDetect->setObjectName(QStringLiteral("btnDetect"));
    m_txtFlashFile->setObjectName(QStringLiteral("txtFlashFile"));
    m_txtEepromFile->setObjectName(QStringLiteral("txtEepromFile"));
    m_cmbFlashFormat->setObjectName(QStringLiteral("cmbFlashFormat"));
    m_cmbEepromFormat->setObjectName(QStringLiteral("cmbEepromFormat"));
    m_rbFlashWrite->setObjectName(QStringLiteral("rbFlashWrite"));
    m_rbFlashRead->setObjectName(QStringLiteral("rbFlashRead"));
    m_rbFlashVerify->setObjectName(QStringLiteral("rbFlashVerify"));
    m_rbEepromWrite->setObjectName(QStringLiteral("rbEepromWrite"));
    m_rbEepromRead->setObjectName(QStringLiteral("rbEepromRead"));
    m_rbEepromVerify->setObjectName(QStringLiteral("rbEepromVerify"));
    m_cbForce->setObjectName(QStringLiteral("cbForce"));
    m_cbNoVerify->setObjectName(QStringLiteral("cbNoVerify"));
    m_cbDisableFlashErase->setObjectName(QStringLiteral("cbDisableFlashErase"));
    m_cbEraseFlashEEPROM->setObjectName(QStringLiteral("cbEraseFlashEEPROM"));
    m_cbDoNotWrite->setObjectName(QStringLiteral("cbDoNotWrite"));
    m_cmbVerbose->setObjectName(QStringLiteral("cmbVerbose"));
    m_txtLFuse->setObjectName(QStringLiteral("txtLFuse"));
    m_txtHFuse->setObjectName(QStringLiteral("txtHFuse"));
    m_txtEFuse->setObjectName(QStringLiteral("txtEFuse"));
    m_txtLock->setObjectName(QStringLiteral("txtLock"));
    m_cbSetFuses->setObjectName(QStringLiteral("cbSetFuses"));
    m_cbSetLock->setObjectName(QStringLiteral("cbSetLock"));
    m_txtAdditional->setObjectName(QStringLiteral("txtAdditional"));
    m_txtCmdLine->setObjectName(QStringLiteral("txtCmdLine"));
    m_btnProgram->setObjectName(QStringLiteral("btnProgram"));
    m_btnForceStop->setObjectName(QStringLiteral("btnForceStop"));
    m_btnDetect->setObjectName(QStringLiteral("btnDetect"));
    m_btnReadFuses->setObjectName(QStringLiteral("btnReadFuses"));
    m_btnReadLock->setObjectName(QStringLiteral("btnReadLock"));
    m_btnWriteFuses->setObjectName(QStringLiteral("btnWriteFuses"));
    m_btnWriteLock->setObjectName(QStringLiteral("btnWriteLock"));
    m_btnFlashGo->setObjectName(QStringLiteral("btnFlashGo"));
    m_btnEepromGo->setObjectName(QStringLiteral("btnEepromGo"));
    m_lblFlashSize->setObjectName(QStringLiteral("lblFlashSize"));
    m_lblEepromSize->setObjectName(QStringLiteral("lblEepromSize"));
    m_lblSig->setObjectName(QStringLiteral("lblSig"));
    m_console->setObjectName(QStringLiteral("console"));
    m_gbPresets->setObjectName(QStringLiteral("gbPresets"));
    m_gbProgrammer->setObjectName(QStringLiteral("gbProgrammer"));
    m_gbMcu->setObjectName(QStringLiteral("gbMcu"));
    m_gbFlash->setObjectName(QStringLiteral("gbFlash"));
    m_gbEeprom->setObjectName(QStringLiteral("gbEeprom"));
    m_gbFuseLock->setObjectName(QStringLiteral("gbFuseLock"));
    m_gbOptions->setObjectName(QStringLiteral("gbOptions"));
    m_gbAdditional->setObjectName(QStringLiteral("gbAdditional"));

    // Populate combos whose items depend on translations.
    refreshFileFormatCombos();

    m_cmbVerbose->blockSignals(true);
    for (int i = 0; i <= 4; ++i)
        m_cmbVerbose->addItem(QString::number(i), i);
    m_cmbVerbose->setCurrentIndex(0);
    m_cmbVerbose->blockSignals(false);

    for (const UsbAspFreq &f : usbAspFreqs())
        m_cmbUsbAspFreq->addItem(f.name);

    // Console sink
    m_log.addSink([this](const QString &text, LogColor color) {
        if (m_echoLog && !text.isEmpty())
            fwrite(text.toUtf8().constData(), 1, static_cast<size_t>(text.toUtf8().size()), stdout);
        if (text.isEmpty()) {
            m_console->clear();
            return;
        }
        QTextCursor cursor(m_console->document());
        cursor.movePosition(QTextCursor::End);
        QTextCharFormat fmt;
        fmt.setForeground(colorFor(color));
        cursor.insertText(text, fmt);
        if (text.contains(QLatin1Char('\n'))) {
            m_console->moveCursor(QTextCursor::End);
            m_console->ensureCursorVisible();
        }
    });

    Language::instance().apply(this);
    // Re-translate items of combos built from keys before apply().
    refreshFileFormatCombos();
    m_cmbVerbose->setItemText(0, QStringLiteral("0"));

    buildTooltips();
    applyTooltips();
    connectSignals();

    connect(&m_avrdude, &AvrdudeRunner::processStarted, this, [this]() {
        m_statusLabel->setText(Language::instance().get(QStringLiteral("_STATUSRUNNING")));
    });
    connect(&m_avrdude, &AvrdudeRunner::processFinished, this, [this]() {
        m_statusLabel->setText(Language::instance().get(QStringLiteral("_STATUSREADY")));
    });

    setWindowTitleWithVersion();
    regenerate();
    enableControls();
    showLoadingOverlay();
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);

    // --- Row 0: presets + options/about ---
    auto *row0 = new QHBoxLayout();
    m_gbPresets = new QGroupBox(QStringLiteral("_GRP_PRESET"), central);
    auto *presetLayout = new QHBoxLayout(m_gbPresets);
    m_cmbPresets = new QComboBox(m_gbPresets);
    m_cmbPresets->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_btnPresetMgr = new QPushButton(QStringLiteral("_PRESETMGR"), m_gbPresets);
    presetLayout->addWidget(m_cmbPresets, 1);
    presetLayout->addWidget(m_btnPresetMgr);
    row0->addWidget(m_gbPresets, 1);
    m_btnOptions = new QPushButton(QStringLiteral("_BTN_OPTIONS"), central);
    m_btnAbout = new QPushButton(QStringLiteral("?"), central);
    m_btnAbout->setFixedWidth(36);
    row0->addWidget(m_btnOptions);
    row0->addWidget(m_btnAbout);
    root->addLayout(row0);

    m_gbProgrammer = new QGroupBox(QStringLiteral("_GRP_PROGRAMMER"), central);
    auto *progGrid = new QGridLayout(m_gbProgrammer);
    m_cmbProg = new QComboBox(m_gbProgrammer);
    m_cmbProg->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_cmbProg->setMinimumContentsLength(20);
    // Non-editable QComboBox on the Fusion style uses a menu-like popup without a
    // scrollbar (SH_ComboBox_Popup == 1), which makes items beyond the screen
    // unreachable. A read-only editable combo gets the normal scrollable list popup.
    m_cmbProg->setEditable(true);
    m_cmbProg->lineEdit()->setReadOnly(true);
    m_cmbProg->setInsertPolicy(QComboBox::NoInsert);
    m_cmbProg->setMaxVisibleItems(16);
    progGrid->addWidget(m_cmbProg, 0, 0, 1, 4);

    progGrid->addWidget(new QLabel(QStringLiteral("_PORT"), m_gbProgrammer), 1, 0);
    m_cmbPort = new PortComboBox(m_gbProgrammer);
    m_cmbPort->setMinimumContentsLength(12);
    progGrid->addWidget(m_cmbPort, 1, 1, 1, 3);

    progGrid->addWidget(new QLabel(QStringLiteral("_BAUDRATE"), m_gbProgrammer), 2, 0);
    m_txtBaudRate = new QLineEdit(m_gbProgrammer);
    m_txtBaudRate->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9.]{0,10}")), m_txtBaudRate));
    progGrid->addWidget(m_txtBaudRate, 2, 1);

    progGrid->addWidget(new QLabel(QStringLiteral("_BITCLOCK"), m_gbProgrammer), 2, 2);
    m_bitClockStack = new QStackedWidget(m_gbProgrammer);
    m_txtBitClock = new QLineEdit(m_bitClockStack);
    m_txtBitClock->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9.]{0,10}")), m_txtBitClock));
    m_cmbUsbAspFreq = new QComboBox(m_bitClockStack);
    m_bitClockStack->addWidget(m_txtBitClock);
    m_bitClockStack->addWidget(m_cmbUsbAspFreq);
    m_bitClockStack->setCurrentWidget(m_txtBitClock);
    progGrid->addWidget(m_bitClockStack, 2, 3);
    (static_cast<PortComboBox *>(m_cmbPort))->onShowPopup = [this]() { refreshPortList(); };

    m_gbMcu = new QGroupBox(QStringLiteral("_GRP_MCU"), central);
    auto *mcuOuter = new QVBoxLayout(m_gbMcu);
    auto *mcuGrid = new QGridLayout();
    m_cmbMcu = new QComboBox(m_gbMcu);
    m_cmbMcu->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_cmbMcu->setMinimumContentsLength(16);
    m_cmbMcu->setEditable(true);
    m_cmbMcu->lineEdit()->setReadOnly(true);
    m_cmbMcu->setInsertPolicy(QComboBox::NoInsert);
    m_cmbMcu->setMaxVisibleItems(16);
    mcuGrid->addWidget(m_cmbMcu, 0, 0, 1, 3);

    m_btnDetect = new QPushButton(QStringLiteral("_DETECT"), m_gbMcu);
    mcuGrid->addWidget(m_btnDetect, 0, 3);

    mcuGrid->addWidget(new QLabel(QStringLiteral("_FLASHSZ"), m_gbMcu), 1, 0);
    m_lblFlashSize = new QLabel(QStringLiteral("-"), m_gbMcu);
    mcuGrid->addWidget(m_lblFlashSize, 1, 1);
    mcuGrid->addWidget(new QLabel(QStringLiteral("_EEPROMSZ"), m_gbMcu), 1, 2);
    m_lblEepromSize = new QLabel(QStringLiteral("-"), m_gbMcu);
    mcuGrid->addWidget(m_lblEepromSize, 1, 3);

    mcuGrid->addWidget(new QLabel(QStringLiteral("Sig:"), m_gbMcu), 2, 0);
    m_lblSig = new QLabel(QStringLiteral("-"), m_gbMcu);
    mcuGrid->addWidget(m_lblSig, 2, 1, 1, 3);
    mcuGrid->setColumnStretch(1, 1);
    mcuGrid->setColumnStretch(3, 1);
    mcuOuter->addLayout(mcuGrid);
    mcuOuter->addStretch();

    // Common grid: column 0 holds Programmer/Flash/EEPROM/Options (same width),
    // column 1 holds MCU and the Fuses & lock bits group (which spans the
    // Flash+EEPROM rows, so its bottom edge matches the EEPROM group).
    auto *mainGrid = new QGridLayout();

    // Flash group
    m_gbFlash = new QGroupBox(QStringLiteral("_GRP_FLASH"), central);
    m_gbFlash->setAcceptDrops(true);
    auto *flashGrid = new QGridLayout(m_gbFlash);
    m_barFlash = new UsageBar(m_gbFlash);
    flashGrid->addWidget(m_barFlash, 0, 0, 1, 2);
    m_txtFlashFile = new QLineEdit(m_gbFlash);
    flashGrid->addWidget(m_txtFlashFile, 1, 0);
    m_btnFlashBrowse = new QPushButton(QStringLiteral("..."), m_gbFlash);
    m_btnFlashBrowse->setFixedWidth(32);
    flashGrid->addWidget(m_btnFlashBrowse, 1, 1);

    auto *flashRow = new QHBoxLayout();
    flashRow->addWidget(new QLabel(QStringLiteral("_FORMAT"), m_gbFlash));
    m_cmbFlashFormat = new QComboBox(m_gbFlash);
    flashRow->addWidget(m_cmbFlashFormat);
    m_rbFlashWrite = new QRadioButton(QStringLiteral("_WRITE"), m_gbFlash);
    m_rbFlashRead = new QRadioButton(QStringLiteral("_READ"), m_gbFlash);
    m_rbFlashVerify = new QRadioButton(QStringLiteral("_VERIFY"), m_gbFlash);
    m_rbFlashWrite->setChecked(true);
    flashRow->addWidget(m_rbFlashWrite);
    flashRow->addWidget(m_rbFlashRead);
    flashRow->addWidget(m_rbFlashVerify);
    flashRow->addStretch();
    m_btnFlashGo = new QPushButton(QStringLiteral("_GO"), m_gbFlash);
    flashRow->addWidget(m_btnFlashGo);
    flashGrid->addLayout(flashRow, 2, 0, 1, 2);

    // EEPROM group
    m_gbEeprom = new QGroupBox(QStringLiteral("_GRP_EEPROM"), central);
    m_gbEeprom->setAcceptDrops(true);
    auto *eepromGrid = new QGridLayout(m_gbEeprom);
    m_barEeprom = new UsageBar(m_gbEeprom);
    eepromGrid->addWidget(m_barEeprom, 0, 0, 1, 2);
    m_txtEepromFile = new QLineEdit(m_gbEeprom);
    eepromGrid->addWidget(m_txtEepromFile, 1, 0);
    m_btnEepromBrowse = new QPushButton(QStringLiteral("..."), m_gbEeprom);
    m_btnEepromBrowse->setFixedWidth(32);
    eepromGrid->addWidget(m_btnEepromBrowse, 1, 1);

    auto *eepromRow = new QHBoxLayout();
    eepromRow->addWidget(new QLabel(QStringLiteral("_FORMAT"), m_gbEeprom));
    m_cmbEepromFormat = new QComboBox(m_gbEeprom);
    eepromRow->addWidget(m_cmbEepromFormat);
    m_rbEepromWrite = new QRadioButton(QStringLiteral("_WRITE"), m_gbEeprom);
    m_rbEepromRead = new QRadioButton(QStringLiteral("_READ"), m_gbEeprom);
    m_rbEepromVerify = new QRadioButton(QStringLiteral("_VERIFY"), m_gbEeprom);
    m_rbEepromWrite->setChecked(true);
    eepromRow->addWidget(m_rbEepromWrite);
    eepromRow->addWidget(m_rbEepromRead);
    eepromRow->addWidget(m_rbEepromVerify);
    eepromRow->addStretch();
    m_btnEepromGo = new QPushButton(QStringLiteral("_GO"), m_gbEeprom);
    eepromRow->addWidget(m_btnEepromGo);
    eepromGrid->addLayout(eepromRow, 2, 0, 1, 2);

    // Options group
    m_gbOptions = new QGroupBox(QStringLiteral("_GRP_OPTIONS"), central);
    auto *optGrid = new QGridLayout(m_gbOptions);
    m_cbForce = new QCheckBox(QStringLiteral("_FORCE"), m_gbOptions);
    m_cbNoVerify = new QCheckBox(QStringLiteral("_DISVERIFY"), m_gbOptions);
    m_cbDisableFlashErase = new QCheckBox(QStringLiteral("_DISFLASHERASE"), m_gbOptions);
    m_cbEraseFlashEEPROM = new QCheckBox(QStringLiteral("_ERASEFLASHEEP"), m_gbOptions);
    m_cbDoNotWrite = new QCheckBox(QStringLiteral("_DONOTWRITE"), m_gbOptions);
    optGrid->addWidget(m_cbForce, 0, 0);
    optGrid->addWidget(m_cbDisableFlashErase, 0, 1);
    optGrid->addWidget(m_cbNoVerify, 1, 0);
    optGrid->addWidget(m_cbEraseFlashEEPROM, 1, 1);
    optGrid->addWidget(m_cbDoNotWrite, 2, 0);

    auto *verbRow = new QHBoxLayout();
    verbRow->addWidget(new QLabel(QStringLiteral("_VERBOSITY"), m_gbOptions));
    m_cmbVerbose = new QComboBox(m_gbOptions);
    verbRow->addWidget(m_cmbVerbose);
    verbRow->addStretch();
    optGrid->addLayout(verbRow, 2, 1);

    auto *progRow = new QHBoxLayout();
    m_btnProgram = new QPushButton(QStringLiteral("_DOPROGRAM"), m_gbOptions);
    QFont bold = m_btnProgram->font();
    bold.setBold(true);
    m_btnProgram->setFont(bold);
    m_btnProgram->setMinimumHeight(32);
    m_btnForceStop = new QPushButton(QStringLiteral("_DOSTOP"), m_gbOptions);
    m_btnForceStop->setMinimumHeight(32);
    progRow->addWidget(m_btnProgram, 1);
    progRow->addWidget(m_btnForceStop);
    optGrid->addLayout(progRow, 3, 0, 1, 2);
    m_gbOptions->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_gbFlash->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_gbEeprom->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_gbProgrammer->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_gbMcu->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding);

    // Fuses & lock bits group
    m_gbFuseLock = new QGroupBox(QStringLiteral("_GRP_FUSELOCK"), central);
    auto *fuseOuter = new QVBoxLayout(m_gbFuseLock);
    auto *fuseGrid = new QGridLayout();
    auto makeFuseEdit = [this](QWidget *parent) {
        auto *edit = new QLineEdit(parent);
        edit->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("[0-9A-Fa-fxX]{0,4}")), edit));
        edit->setFixedWidth(84);
        return edit;
    };
    fuseGrid->addWidget(new QLabel(QStringLiteral("H"), m_gbFuseLock), 0, 0);
    m_txtHFuse = makeFuseEdit(m_gbFuseLock);
    fuseGrid->addWidget(m_txtHFuse, 0, 1);
    fuseGrid->addWidget(new QLabel(QStringLiteral("L"), m_gbFuseLock), 1, 0);
    m_txtLFuse = makeFuseEdit(m_gbFuseLock);
    fuseGrid->addWidget(m_txtLFuse, 1, 1);
    fuseGrid->addWidget(new QLabel(QStringLiteral("E"), m_gbFuseLock), 2, 0);
    m_txtEFuse = makeFuseEdit(m_gbFuseLock);
    fuseGrid->addWidget(m_txtEFuse, 2, 1);
    fuseGrid->addWidget(new QLabel(QStringLiteral("LB"), m_gbFuseLock), 3, 0);
    m_txtLock = makeFuseEdit(m_gbFuseLock);
    fuseGrid->addWidget(m_txtLock, 3, 1);

    m_cbSetFuses = new QCheckBox(QStringLiteral("_SETFUSES"), m_gbFuseLock);
    m_cbSetLock = new QCheckBox(QStringLiteral("_SETLOCK"), m_gbFuseLock);
    fuseGrid->addWidget(m_cbSetFuses, 0, 2);
    fuseGrid->addWidget(m_cbSetLock, 1, 2);

    auto *fuseBtnGrid = new QGridLayout();
    m_btnReadFuses = new QPushButton(QStringLiteral("_READ"), m_gbFuseLock);
    m_btnWriteFuses = new QPushButton(QStringLiteral("_WRITE"), m_gbFuseLock);
    m_btnReadLock = new QPushButton(QStringLiteral("_READ"), m_gbFuseLock);
    m_btnWriteLock = new QPushButton(QStringLiteral("_WRITE"), m_gbFuseLock);
    fuseBtnGrid->addWidget(m_btnReadFuses, 0, 0);
    fuseBtnGrid->addWidget(m_btnWriteFuses, 0, 1);
    fuseBtnGrid->addWidget(m_btnReadLock, 1, 0);
    fuseBtnGrid->addWidget(m_btnWriteLock, 1, 1);
    fuseGrid->addLayout(fuseBtnGrid, 2, 2, 2, 1);

    m_btnFuseSelector = new QPushButton(QStringLiteral("_BITSELECTOR"), m_gbFuseLock);
    m_btnFuseSelector->setObjectName(QStringLiteral("btnFuseSelector"));
    fuseGrid->addWidget(m_btnFuseSelector, 4, 0);
    m_btnFuseInfo = new QPushButton(QStringLiteral("_FUSEINFO"), m_gbFuseLock);
    m_btnFuseInfo->setObjectName(QStringLiteral("btnFuseInfo"));
    m_btnFuseInfo->setToolTip(QStringLiteral("_TOOLTIP_FUSEINFO"));
    fuseGrid->addWidget(m_btnFuseInfo, 4, 1);
    m_lblFuseLink = new QLabel(QStringLiteral("_FUSESETTINGS"), m_gbFuseLock);
    m_lblFuseLink->setCursor(Qt::PointingHandCursor);
    m_lblFuseLink->setToolTip(QStringLiteral("https://www.engbedded.com/fusecalc"));
    fuseGrid->addWidget(m_lblFuseLink, 4, 2);
    fuseOuter->addLayout(fuseGrid);
    fuseOuter->addStretch();
    m_gbFuseLock->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    mainGrid->addWidget(m_gbProgrammer, 0, 0);
    mainGrid->addWidget(m_gbMcu, 0, 1);
    mainGrid->addWidget(m_gbFlash, 1, 0);
    mainGrid->addWidget(m_gbFuseLock, 1, 1, 2, 1);
    mainGrid->addWidget(m_gbEeprom, 2, 0);
    mainGrid->addWidget(m_gbOptions, 3, 0);
    mainGrid->setColumnStretch(0, 1);
    mainGrid->setColumnStretch(1, 0);
    root->addLayout(mainGrid);

    // --- Additional command line args (right above the command preview) ---
    m_gbAdditional = new QGroupBox(QStringLiteral("_GRP_ADDCMDARGS"), central);
    m_gbAdditional->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *addLayout = new QVBoxLayout(m_gbAdditional);
    m_txtAdditional = new QLineEdit(m_gbAdditional);
    addLayout->addWidget(m_txtAdditional);
    root->addWidget(m_gbAdditional);

    // --- Command line preview ---
    m_txtCmdLine = new QLineEdit(central);
    m_txtCmdLine->setReadOnly(true);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    m_txtCmdLine->setFont(mono);
    root->addWidget(m_txtCmdLine);

    // --- Console ---
    m_console = new QPlainTextEdit(central);
    m_console->setReadOnly(true);
    m_console->setFont(mono);
    m_console->setStyleSheet(QStringLiteral("QPlainTextEdit { background-color: #1e1e1e; color: #d6d6d6; }"));
    m_console->setMinimumHeight(140);
    m_console->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_console, &QPlainTextEdit::customContextMenuRequested, this, [this](const QPoint &pos) {
        QMenu menu(this);
        QAction *selAll = menu.addAction(QStringLiteral("Select all"));
        QAction *copy = menu.addAction(QStringLiteral("Copy"));
        QAction *clear = menu.addAction(QStringLiteral("Clear"));
        QAction *chosen = menu.exec(m_console->mapToGlobal(pos));
        if (chosen == selAll)
            m_console->selectAll();
        else if (chosen == copy && m_console->textCursor().hasSelection())
            QApplication::clipboard()->setText(m_console->textCursor().selectedText());
        else if (chosen == clear)
            m_log.clear();
    });
    root->addWidget(m_console, 1);

    setCentralWidget(central);

    // --- Status bar ---
    // The status bar height must stay constant: tooltips for flash/EEPROM fields are
    // multi-line and must not change the height of the bar (and of the console).
    // Only one of "Ready"/hint is visible at a time; the hint text is aligned with
    // the left edge of the console (see updateStatusBarAlignment()).
    statusBar()->setSizeGripEnabled(false);
    m_statusContainer = new QWidget(statusBar());
    m_statusContainer->setObjectName(QStringLiteral("statusContainer"));
    auto *statusLayout = new QHBoxLayout(m_statusContainer);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(0);
    m_statusLabel = new QLabel(QStringLiteral("_STATUSREADY"), m_statusContainer);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    m_statusLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_tooltipLabel = new QLabel(QString(), m_statusContainer);
    m_tooltipLabel->setObjectName(QStringLiteral("tooltipLabel"));
    m_tooltipLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    m_tooltipLabel->setMinimumWidth(0);
    m_tooltipLabel->setWordWrap(false);
    m_tooltipLabel->hide();
    statusLayout->addWidget(m_statusLabel);
    statusLayout->addWidget(m_tooltipLabel, 1);
    statusBar()->addWidget(m_statusContainer, 1);
    statusBar()->setFixedHeight(statusBar()->sizeHint().height());

    // --- Loading overlay ---
    m_loadingLabel = new QLabel(QStringLiteral("L o a d i n g . . ."), central);
    m_loadingLabel->setAlignment(Qt::AlignCenter);
    QFont lf = m_loadingLabel->font();
    lf.setPointSizeF(lf.pointSizeF() * 1.8);
    lf.setBold(true);
    m_loadingLabel->setFont(lf);
    m_loadingLabel->setCursor(Qt::WaitCursor);
    m_loadingLabel->setGeometry(0, 0, central->width(), qMax(60, m_console->y()));
    m_loadingLabel->raise();
}

void MainWindow::buildTooltips()
{
    m_tooltipData = {
        {m_cmbProg, QStringLiteral("_TOOLTIP_PROGRAMMER")},
        {m_cmbMcu, QStringLiteral("_TOOLTIP_MCU")},
        {m_cmbPort, QStringLiteral("_TOOLTIP_PORT")},
        {m_txtBaudRate, QStringLiteral("_TOOLTIP_BAUDRATE")},
        {m_txtBitClock, QStringLiteral("_TOOLTIP_BITCLOCK")},
        {m_txtFlashFile, QStringLiteral("_TOOLTIP_FLASHFILE")},
        {m_txtEepromFile, QStringLiteral("_TOOLTIP_EEPROMFILE")},
        {m_cbForce, QStringLiteral("_TOOLTIP_FORCE")},
        {m_cbNoVerify, QStringLiteral("_TOOLTIP_NOVERIFY")},
        {m_cbDisableFlashErase, QStringLiteral("_TOOLTIP_NOERASE")},
        {m_cbEraseFlashEEPROM, QStringLiteral("_TOOLTIP_ERASEBOTH")},
        {m_cbDoNotWrite, QStringLiteral("_TOOLTIP_NOWRITE")},
        {m_txtLFuse, QStringLiteral("_TOOLTIP_LOWFUSE")},
        {m_txtHFuse, QStringLiteral("_TOOLTIP_HIGHFUSE")},
        {m_txtEFuse, QStringLiteral("_TOOLTIP_EXFUSE")},
        {m_txtLock, QStringLiteral("_TOOLTIP_LOCKBITS")},
        {m_btnFlashGo, QStringLiteral("_TOOLTIP_ONLYFLASH")},
        {m_btnEepromGo, QStringLiteral("_TOOLTIP_ONLYEEPROM")},
        {m_btnWriteFuses, QStringLiteral("_TOOLTIP_WRITEFUSES")},
        {m_btnWriteLock, QStringLiteral("_TOOLTIP_WRITELOCK")},
        {m_btnReadFuses, QStringLiteral("_TOOLTIP_READFUSES")},
        {m_btnReadLock, QStringLiteral("_TOOLTIP_READLOCK")},
        {m_cbSetFuses, QStringLiteral("_TOOLTIP_WRITEFUSESPROG")},
        {m_cbSetLock, QStringLiteral("_TOOLTIP_WRITELOCKPROG")},
    };
    for (QObject *obj : m_tooltipData.keys()) {
        if (auto *w = qobject_cast<QWidget *>(obj))
            w->installEventFilter(this);
    }
    m_gbFlash->installEventFilter(this);
    m_gbEeprom->installEventFilter(this);
    m_lblFuseLink->installEventFilter(this);
}

void MainWindow::applyTooltips()
{
    const bool enabled = m_settings.toolTips();
    const Language &lang = Language::instance();
    for (auto it = m_tooltipData.constBegin(); it != m_tooltipData.constEnd(); ++it) {
        if (auto *w = qobject_cast<QWidget *>(it.key()))
            w->setToolTip(enabled ? lang.get(it.value()) : QString());
    }
}

void MainWindow::connectSignals()
{
    connect(m_btnPresetMgr, &QPushButton::clicked, this, &MainWindow::onPresetManager);
    connect(m_btnOptions, &QPushButton::clicked, this, &MainWindow::onOptions);
    connect(m_btnAbout, &QPushButton::clicked, this, &MainWindow::onAbout);
    connect(m_btnDetect, &QPushButton::clicked, this, &MainWindow::onDetect);

    connect(m_cmbProg, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onProgrammerChanged(); });
    connect(m_cmbMcu, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onMcuChanged(); });
    connect(m_cmbPort, &QComboBox::editTextChanged, this, [this](const QString &) { onControlChanged(); });
    connect(m_txtBaudRate, &QLineEdit::textChanged, this, [this](const QString &) { onControlChanged(); });
    connect(m_txtBitClock, &QLineEdit::textChanged, this, [this](const QString &) { onControlChanged(); });
    connect(m_cmbUsbAspFreq, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &MainWindow::onUsbAspFreqChanged);

    connect(m_cmbFlashFormat, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onControlChanged(); });
    connect(m_cmbEepromFormat, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onControlChanged(); });
    connect(m_txtFlashFile, &QLineEdit::textChanged, this, [this](const QString &) {
        if (m_loading)
            return;
        refreshFileSize(true, true);
        onControlChanged();
    });
    connect(m_txtEepromFile, &QLineEdit::textChanged, this, [this](const QString &) {
        if (m_loading)
            return;
        refreshFileSize(false, true);
        onControlChanged();
    });
    connect(m_cmbVerbose, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onControlChanged(); });
    connect(m_txtAdditional, &QLineEdit::textChanged, this, [this](const QString &) { onControlChanged(); });

    connect(m_cbForce, &QCheckBox::toggled, this, [this](bool) { onControlChanged(); });
    connect(m_cbNoVerify, &QCheckBox::toggled, this, [this](bool) { onControlChanged(); });
    connect(m_cbDisableFlashErase, &QCheckBox::toggled, this, [this](bool) { onControlChanged(); });
    connect(m_cbEraseFlashEEPROM, &QCheckBox::toggled, this, [this](bool) { onControlChanged(); });
    connect(m_cbDoNotWrite, &QCheckBox::toggled, this, [this](bool) { onControlChanged(); });
    connect(m_cbSetFuses, &QCheckBox::toggled, this, [this](bool) { onControlChanged(); });
    connect(m_cbSetLock, &QCheckBox::toggled, this, [this](bool) { onControlChanged(); });

    connect(m_txtLFuse, &QLineEdit::textChanged, this, [this](const QString &) { onControlChanged(); });
    connect(m_txtHFuse, &QLineEdit::textChanged, this, [this](const QString &) { onControlChanged(); });
    connect(m_txtEFuse, &QLineEdit::textChanged, this, [this](const QString &) { onControlChanged(); });
    connect(m_txtLock, &QLineEdit::textChanged, this, [this](const QString &) { onControlChanged(); });

    connect(m_rbFlashWrite, &QRadioButton::toggled, this, [this](bool on) {
        if (on && !m_loading)
            onFlashOpChanged(QStringLiteral("w"));
    });
    connect(m_rbFlashRead, &QRadioButton::toggled, this, [this](bool on) {
        if (on && !m_loading)
            onFlashOpChanged(QStringLiteral("r"));
    });
    connect(m_rbFlashVerify, &QRadioButton::toggled, this, [this](bool on) {
        if (on && !m_loading)
            onFlashOpChanged(QStringLiteral("v"));
    });
    connect(m_rbEepromWrite, &QRadioButton::toggled, this, [this](bool on) {
        if (on && !m_loading)
            onEepromOpChanged(QStringLiteral("w"));
    });
    connect(m_rbEepromRead, &QRadioButton::toggled, this, [this](bool on) {
        if (on && !m_loading)
            onEepromOpChanged(QStringLiteral("r"));
    });
    connect(m_rbEepromVerify, &QRadioButton::toggled, this, [this](bool on) {
        if (on && !m_loading)
            onEepromOpChanged(QStringLiteral("v"));
    });

    connect(m_btnFlashBrowse, &QPushButton::clicked, this, [this]() { onBrowse(true); });
    connect(m_btnEepromBrowse, &QPushButton::clicked, this, [this]() { onBrowse(false); });
    connect(m_btnFlashGo, &QPushButton::clicked, this, &MainWindow::onFlashGo);
    connect(m_btnEepromGo, &QPushButton::clicked, this, &MainWindow::onEepromGo);
    connect(m_btnProgram, &QPushButton::clicked, this, &MainWindow::onProgram);
    connect(m_btnForceStop, &QPushButton::clicked, this, &MainWindow::onStop);
    connect(m_btnReadFuses, &QPushButton::clicked, this, &MainWindow::onReadFuses);
    connect(m_btnWriteFuses, &QPushButton::clicked, this, &MainWindow::onWriteFuses);
    connect(m_btnReadLock, &QPushButton::clicked, this, &MainWindow::onReadLock);
    connect(m_btnWriteLock, &QPushButton::clicked, this, &MainWindow::onWriteLock);
    connect(m_btnFuseSelector, &QPushButton::clicked, this, &MainWindow::onFuseSelector);
    connect(m_btnFuseInfo, &QPushButton::clicked, this, &MainWindow::showFuseSummary);
    connect(m_cmbPresets, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onPresetChanged(); });
    connect(m_lblFuseLink, &QLabel::linkActivated, this, [this](const QString &) { onFuseSettingsLink(); });
}

void MainWindow::reloadLanguage()
{
    const QString langsDir = paths::dataDir() + QStringLiteral("/Languages");
    QString err;
    if (!Language::instance().load(langsDir, m_settings.language(), &err)) {
        m_log.write(QStringLiteral("Error loading languages: %1\n").arg(err), LogColor::Error);
        Language::instance().load(langsDir, QStringLiteral("english"), nullptr);
    }

    Language::instance().apply(this);
    setWindowTitleWithVersion();
    refreshFileFormatCombos();
    updateProgMcuCombos(); // rebuilds placeholder texts and preserves the selection
    applyTooltips();
    setStatusHint(QString());
    m_statusLabel->setText(Language::instance().get(
        m_avrdude.isRunning() ? QStringLiteral("_STATUSRUNNING") : QStringLiteral("_STATUSREADY")));
    regenerate();
    enableControls();
    updateMcuLabels();
    updateStatusBarAlignment();
    if (m_fuseSummary && m_fuseSummary->isVisible())
        showFuseSummary();
}

QString MainWindow::summary() const
{
    return QStringLiteral("version=%1\nprogrammers=%2\nmcus=%3\nbinary=%4\nconfig=%5\ndata=%6\n")
        .arg(m_avrdude.version())
        .arg(m_conf.activeProgrammers())
        .arg(m_conf.activeMcus())
        .arg(m_avrdude.binary())
        .arg(m_settings.fileName())
        .arg(paths::dataDir());
}

void MainWindow::showLoadingOverlay()
{
    if (m_loadingLabel)
        m_loadingLabel->show();
}

void MainWindow::hideLoadingOverlay()
{
    if (m_loadingLabel) {
        m_loadingLabel->hide();
        m_loadingLabel->deleteLater();
        m_loadingLabel = nullptr;
    }
}

void MainWindow::setWindowTitleWithVersion()
{
    const QString ver = m_avrdude.version().isEmpty()
                            ? QStringLiteral("avrdude version UNKNOWN")
                            : m_avrdude.version();
    setWindowTitle(QStringLiteral("%1 %2 (%3)").arg(QLatin1String(kAppName), QLatin1String(kAppVersion), ver));
}

void MainWindow::refreshFileFormatCombos()
{
    const Language &lang = Language::instance();
    for (QComboBox *cmb : {m_cmbFlashFormat, m_cmbEepromFormat}) {
        const QString current = cmb->currentData().toString();
        cmb->blockSignals(true);
        cmb->clear();
        for (const FileFormat &f : fileFormats())
            cmb->addItem(lang.get(f.descKey), f.id);
        int idx = cmb->findData(current);
        if (idx < 0)
            idx = 0;
        cmb->setCurrentIndex(idx);
        cmb->blockSignals(false);
    }
}

void MainWindow::reloadAvrdude()
{
    auto usableFile = [](const QString &p) {
        const QFileInfo fi(p);
        return fi.isFile() && fi.isExecutable();
    };

    const QString configuredBinary = m_settings.avrdudeLoc();
    QString configuredConf = m_settings.avrdudeConfLoc();
    const QString badConf = configuredConf;

    // --- avrdude binary -------------------------------------------------
    QString binLoc = configuredBinary;
    bool binFallback = false;
    if (!binLoc.isEmpty() && !usableFile(binLoc)) {
        binLoc.clear();
        binFallback = true;
    }

    m_avrdude.load(binLoc, configuredConf);
    QString ver = m_avrdude.detectVersion();

    if (!binLoc.isEmpty() && ver.isEmpty()) {
        // The file exists and is executable but does not behave like avrdude.
        binLoc.clear();
        binFallback = true;
        m_avrdude.load(QString(), configuredConf);
        ver = m_avrdude.detectVersion();
    }
    if (binFallback) {
        m_settings.setAvrdudeLoc(QString());
        const QString used = m_avrdude.binary().isEmpty() ? QStringLiteral("avrdude") : m_avrdude.binary();
        m_log.warning(QStringLiteral("_FALLBACK_USING"), {configuredBinary, used});
    }
    setWindowTitleWithVersion();

    // --- avrdude.conf ---------------------------------------------------
    QString confLoc = configuredConf;
    bool confFallback = false;
    if (!confLoc.isEmpty() && !QFileInfo(confLoc).isFile()) {
        confLoc.clear();
        confFallback = true;
    }

    m_conf.load(confLoc, m_log);
    if (!confLoc.isEmpty() && m_conf.activeProgrammers() == 0 && m_conf.activeMcus() == 0) {
        // Configured conf is unusable (parsed nothing): try auto-detected one.
        const QString autoConf = paths::resolveAvrdudeConf(QString());
        if (!autoConf.isEmpty() && QFileInfo(autoConf).isFile() && autoConf != confLoc) {
            confLoc.clear();
            confFallback = true;
            m_conf.load(QString(), m_log);
            // Keep the runner in sync with the working config file.
            m_avrdude.load(binLoc, QString());
            m_avrdude.detectVersion();
            setWindowTitleWithVersion();
        }
    }
    if (confFallback && !badConf.isEmpty()) {
        m_settings.setAvrdudeConfLoc(QString());
        m_log.warning(QStringLiteral("_FALLBACK_USING"),
                      {badConf, paths::resolveAvrdudeConf(QString())});
    }
}

void MainWindow::loadAvrSize()
{
    const QString configured = m_settings.avrSizeLoc();
    m_avrsize.load(configured);
    if (!configured.isEmpty() && m_avrsize.binary() != configured)
        m_settings.setAvrSizeLoc(QString());
}

void MainWindow::updateProgMcuCombos()
{
    const QString origProg = progId();
    const QString origMcu = mcuId();

    const QStringList hiddenProgs = m_settings.hiddenProgrammers();
    const QStringList hiddenMcus = m_settings.hiddenMCUs();

    m_cmbProg->blockSignals(true);
    m_cmbMcu->blockSignals(true);
    m_cmbProg->clear();
    m_cmbMcu->clear();

    m_cmbProg->addItem(Language::instance().get(QStringLiteral("_SELECTPROG")), QString());
    for (const auto &p : m_conf.programmers()) {
        if (p->hide(hiddenProgs))
            continue;
        m_cmbProg->addItem(QStringLiteral("%1 . . . (%2)").arg(p->id, p->desc()), p->id);
    }

    m_cmbMcu->addItem(Language::instance().get(QStringLiteral("_SELECTMCU")), QString());
    for (const auto &m : m_conf.mcus()) {
        if (m->hide(hiddenMcus))
            continue;
        m_cmbMcu->addItem(m->desc(), m->id);
    }

    int progIdx = origProg.isEmpty() ? 0 : m_cmbProg->findData(origProg);
    if (progIdx < 0) {
        if (!origProg.isEmpty())
            m_log.warning(QStringLiteral("_PROGNOTFOUND"), {origProg});
        progIdx = 0;
    }
    m_cmbProg->setCurrentIndex(progIdx);

    int mcuIdx = origMcu.isEmpty() ? 0 : m_cmbMcu->findData(origMcu);
    if (mcuIdx < 0) {
        if (!origMcu.isEmpty())
            m_log.warning(QStringLiteral("_MCUNOTFOUND"), {origMcu});
        mcuIdx = 0;
    }
    m_cmbMcu->setCurrentIndex(mcuIdx);

    m_cmbProg->blockSignals(false);
    m_cmbMcu->blockSignals(false);

    updateMcuLabels();
    applyUsbAspMode(false);
    regenerate();
    enableControls();
}

void MainWindow::reloadPresets()
{
    const QString path = paths::presetsFile();
    if (!QFileInfo::exists(path)) {
        const QString def = paths::dataDir() + QStringLiteral("/presets.xml");
        QDir().mkpath(QFileInfo(path).absolutePath());
        if (QFileInfo::exists(def))
            QFile::copy(def, path);
    }

    QString err;
    m_presets.setFilePath(path);
    if (!m_presets.load(&err))
        ui::messageErrorRaw(this, QStringLiteral("An error occurred trying to load presets:\n") + err);
    if (m_presets.items().isEmpty())
        m_presets.add(PresetData(QStringLiteral("Default")));

    refreshPresetCombo(QString());
}

void MainWindow::refreshPresetCombo(const QString &selectName)
{
    m_cmbPresets->blockSignals(true);
    m_cmbPresets->clear();
    for (const PresetData &p : m_presets.items())
        m_cmbPresets->addItem(p.name, p.name);
    int idx = m_cmbPresets->findData(selectName);
    if (idx < 0)
        idx = m_cmbPresets->findData(QStringLiteral("Default"));
    if (idx < 0 && m_cmbPresets->count() > 0)
        idx = 0;
    m_cmbPresets->setCurrentIndex(idx);
    m_cmbPresets->blockSignals(false);
}

void MainWindow::selectInitialPreset()
{
    if (m_presetToLoad.isEmpty()) {
        refreshPresetCombo(QStringLiteral("Default"));
        loadPresetData(m_settings.previousSettings());
        return;
    }

    const PresetData *p = m_presets.findByName(m_presetToLoad);
    if (!p)
        p = m_presets.findByName(QStringLiteral("Default"));
    if (p) {
        refreshPresetCombo(p->name);
        loadPresetData(*p);
    }
}

void MainWindow::applyFixedWindowSize()
{
    if (QLayout *lay = centralWidget()->layout())
        lay->activate();
    adjustSize();
    QSize s = size();
    const QSize minSize(1000, 780);
    s = s.expandedTo(minSize);
    // Never shrink below the layout's size hint: groups such as "Fuses & lock bits"
    // and "Options" must not be compressed.
    setFixedSize(s);
    if (QLayout *lay = centralWidget()->layout())
        lay->activate();
    updateStatusBarAlignment();
    restoreWindowPosition();
}

void MainWindow::setStatusHint(const QString &text)
{
    if (text.isEmpty()) {
        m_tooltipLabel->clear();
        m_tooltipLabel->hide();
        m_statusLabel->show();
        return;
    }
    QString singleLine = text;
    singleLine.replace(QLatin1Char('\n'), QLatin1Char(' '));
    m_statusLabel->hide();
    m_tooltipLabel->setText(singleLine);
    m_tooltipLabel->show();
}

void MainWindow::updateStatusBarAlignment()
{
    if (!m_statusContainer || !m_console)
        return;
    auto *lay = qobject_cast<QHBoxLayout *>(m_statusContainer->layout());
    if (!lay)
        return;
    // Align the status/hint text with the left edge of the console.
    const int desired = m_console->mapTo(this, QPoint(0, 0)).x();
    const int current = m_statusContainer->mapTo(this, QPoint(0, 0)).x();
    const int leftMargin = qMax(0, desired - current);
    if (lay->contentsMargins().left() != leftMargin)
        lay->setContentsMargins(leftMargin, 0, 0, 0);
}

void MainWindow::restoreWindowPosition()
{
    if (!m_settings.hasWindowRect())
        return;
    const QRect r = m_settings.windowRect();
    if (r.topLeft() == QPoint(0, 0))
        return;

    const QScreen *screen = QGuiApplication::screenAt(r.topLeft());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;

    const QRect avail = screen->availableGeometry();
    QRect g(r.topLeft(), size());
    if (g.x() + g.width() > avail.right())
        g.moveLeft(avail.right() - g.width());
    if (g.y() + g.height() > avail.bottom())
        g.moveTop(avail.bottom() - g.height());
    if (g.x() < avail.left())
        g.moveLeft(avail.left());
    if (g.y() < avail.top())
        g.moveTop(avail.top());
    move(g.topLeft());
}

void MainWindow::startup()
{
    if (paths::isPortable())
        m_log.writeLine(QStringLiteral("_IN_PORTABLE_MODE"), LogColor::Pink);

    reloadAvrdude();
    loadAvrSize();

    const QString bitsPath = paths::dataDir() + QStringLiteral("/bits.xml");
    QString ferr;
    if (!m_fuses.load(bitsPath, &ferr))
        ui::messageErrorRaw(this, ui::trKey(QStringLiteral("_ERRORLOADFUSES"), {ferr}));

    updateProgMcuCombos();
    reloadPresets();
    selectInitialPreset();

    applyFixedWindowSize();
    hideLoadingOverlay();
}

// --- State helpers ------------------------------------------------------

Programmer *MainWindow::progPtr() const
{
    const QString id = m_cmbProg->currentData().toString();
    if (id.isEmpty())
        return nullptr;
    for (const auto &p : m_conf.programmers()) {
        if (p->id == id)
            return p.get();
    }
    return nullptr;
}

MCU *MainWindow::mcuPtr() const
{
    const QString id = m_cmbMcu->currentData().toString();
    if (id.isEmpty())
        return nullptr;
    for (const auto &m : m_conf.mcus()) {
        if (m->id == id)
            return m.get();
    }
    return nullptr;
}

QString MainWindow::progId() const
{
    return m_cmbProg->currentData().toString();
}

QString MainWindow::mcuId() const
{
    return m_cmbMcu->currentData().toString();
}

CmdLineState MainWindow::currentState() const
{
    CmdLineState s;
    const Programmer *p = progPtr();
    const MCU *m = mcuPtr();
    s.hasProgrammer = p != nullptr;
    s.programmerId = p ? p->id : QString();
    s.hasMcu = m != nullptr;
    s.mcuId = m ? m->id : QString();
    s.mcuMemoryTypes = m ? m->memoryTypes() : QStringList();
    s.port = m_cmbPort->currentText().trimmed();
    s.baudRate = m_txtBaudRate->text().trimmed();
    s.bitClock = m_txtBitClock->text().trimmed();
    s.force = m_cbForce->isChecked();
    s.disableVerify = m_cbNoVerify->isChecked();
    s.disableFlashErase = m_cbDisableFlashErase->isChecked();
    s.eraseFlashAndEEPROM = m_cbEraseFlashEEPROM->isChecked();
    s.doNotWrite = m_cbDoNotWrite->isChecked();
    s.verbosity = m_cmbVerbose->currentData().toInt();
    s.additionalSettings = m_txtAdditional->text();
    s.flashFile = m_txtFlashFile->text().trimmed();
    s.flashFileFormat = m_cmbFlashFormat->currentData().toString();
    s.flashFileOperation = m_flashOp;
    s.eepromFile = m_txtEepromFile->text().trimmed();
    s.eepromFileFormat = m_cmbEepromFormat->currentData().toString();
    s.eepromFileOperation = m_eepromOp;
    s.lowFuse = m_txtLFuse->text();
    s.highFuse = m_txtHFuse->text();
    s.exFuse = m_txtEFuse->text();
    s.lockSetting = m_txtLock->text();
    s.setFuses = m_cbSetFuses->isChecked();
    s.setLock = m_cbSetLock->isChecked();
    return s;
}

PresetData MainWindow::makePresetData(const QString &name) const
{
    PresetData p;
    p.name = name;
    const Programmer *pr = progPtr();
    const MCU *m = mcuPtr();
    p.programmer = pr ? pr->id : QString();
    p.mcu = m ? m->id : QString();
    p.port = m_cmbPort->currentText().trimmed();
    p.baud = m_txtBaudRate->text().trimmed();
    p.bitclock = m_txtBitClock->text().trimmed();
    p.flashFile = m_txtFlashFile->text().trimmed();
    p.flashFormat = m_cmbFlashFormat->currentData().toString();
    p.flashOp = m_flashOp;
    p.EEPROMFile = m_txtEepromFile->text().trimmed();
    p.EEPROMFormat = m_cmbEepromFormat->currentData().toString();
    p.EEPROMOp = m_eepromOp;
    p.force = m_cbForce->isChecked();
    p.disableVerify = m_cbNoVerify->isChecked();
    p.disableFlashErase = m_cbDisableFlashErase->isChecked();
    p.eraseFlashAndEEPROM = m_cbEraseFlashEEPROM->isChecked();
    p.doNotWrite = m_cbDoNotWrite->isChecked();
    p.lfuse = m_txtLFuse->text();
    p.hfuse = m_txtHFuse->text();
    p.efuse = m_txtEFuse->text();
    p.setFuses = m_cbSetFuses->isChecked();
    p.lockBits = m_txtLock->text();
    p.setLock = m_cbSetLock->isChecked();
    p.additional = m_txtAdditional->text();
    p.verbosity = m_cmbVerbose->currentData().toInt();
    return p;
}

void MainWindow::loadPresetData(const PresetData &item)
{
    m_loading = true;

    if (!item.programmer.isEmpty()) {
        const int idx = m_cmbProg->findData(item.programmer);
        if (idx >= 0)
            m_cmbProg->setCurrentIndex(idx);
        else
            m_log.warning(QStringLiteral("_PROGNOTFOUND"), {item.programmer});
    } else {
        m_cmbProg->setCurrentIndex(0);
    }

    if (!item.mcu.isEmpty()) {
        const int idx = m_cmbMcu->findData(item.mcu);
        if (idx >= 0)
            m_cmbMcu->setCurrentIndex(idx);
        else
            m_log.warning(QStringLiteral("_MCUNOTFOUND"), {item.mcu});
    } else {
        m_cmbMcu->setCurrentIndex(0);
    }

    m_cmbPort->setEditText(item.port);
    m_txtBaudRate->setText(item.baud);
    m_txtBitClock->setText(item.bitclock);

    m_txtFlashFile->setText(item.flashFile);
    const int ff = m_cmbFlashFormat->findData(item.flashFormat);
    if (ff >= 0)
        m_cmbFlashFormat->setCurrentIndex(ff);

    if (item.flashOp == QLatin1String(kFileOpWrite)) {
        m_rbFlashWrite->setChecked(true);
        m_flashOp = QStringLiteral("w");
    } else if (item.flashOp == QLatin1String(kFileOpRead)) {
        m_rbFlashRead->setChecked(true);
        m_flashOp = QStringLiteral("r");
    } else {
        m_rbFlashVerify->setChecked(true);
        m_flashOp = QStringLiteral("v");
    }

    m_txtEepromFile->setText(item.EEPROMFile);
    const int ef = m_cmbEepromFormat->findData(item.EEPROMFormat);
    if (ef >= 0)
        m_cmbEepromFormat->setCurrentIndex(ef);

    if (item.EEPROMOp == QLatin1String(kFileOpWrite)) {
        m_rbEepromWrite->setChecked(true);
        m_eepromOp = QStringLiteral("w");
    } else if (item.EEPROMOp == QLatin1String(kFileOpRead)) {
        m_rbEepromRead->setChecked(true);
        m_eepromOp = QStringLiteral("r");
    } else {
        m_rbEepromVerify->setChecked(true);
        m_eepromOp = QStringLiteral("v");
    }

    m_cbForce->setChecked(item.force);
    m_cbNoVerify->setChecked(item.disableVerify);
    m_cbDisableFlashErase->setChecked(item.disableFlashErase);
    m_cbEraseFlashEEPROM->setChecked(item.eraseFlashAndEEPROM);
    m_cbDoNotWrite->setChecked(item.doNotWrite);

    m_txtLFuse->setText(item.lfuse);
    m_txtHFuse->setText(item.hfuse);
    m_txtEFuse->setText(item.efuse);
    m_cbSetFuses->setChecked(item.setFuses);
    m_txtLock->setText(item.lockBits);
    m_cbSetLock->setChecked(item.setLock);
    m_txtAdditional->setText(item.additional);

    const int vi = m_cmbVerbose->findData(qBound(0, item.verbosity, 4));
    if (vi >= 0)
        m_cmbVerbose->setCurrentIndex(vi);

    applyUsbAspMode(true);

    m_loading = false;

    updateMcuLabels();
    refreshFileSize(true, true);
    refreshFileSize(false, true);
    regenerate();
    enableControls();
}

void MainWindow::applyUsbAspMode(bool fromPreset)
{
    Q_UNUSED(fromPreset);
    const Programmer *p = progPtr();
    if (p && p->id.startsWith(QLatin1String("usbasp"))) {
        if (!m_usbAspMode) {
            m_oldBitClock = m_txtBitClock->text();
            m_usbAspMode = true;
            m_bitClockStack->setCurrentWidget(m_cmbUsbAspFreq);
        }

        // Work out frequency from bit clock (as Form1.loadPresetData does).
        const QString bitClockStr = m_txtBitClock->text();
        bool ok = false;
        const double bitClock = bitClockStr.toDouble(&ok);
        int sel = 0;
        if (!ok || bitClock <= 0.0) {
            sel = 0;
            m_txtBitClock->setText(QString());
        } else {
            int freq = static_cast<int>(1 / (bitClock * 0.000001));
            const auto &freqs = usbAspFreqs();
            if (freq > freqs.at(1).freq)
                freq = freqs.at(1).freq;
            else if (freq < freqs.last().freq)
                freq = freqs.last().freq;
            sel = -1;
            for (int i = 1; i < freqs.size(); ++i) {
                if (freqs.at(i).freq > 0 && freq >= freqs.at(i).freq - 1) {
                    sel = i;
                    break;
                }
            }
            if (sel < 0)
                sel = 0;
            m_txtBitClock->setText(freqs.at(sel).bitClock);
        }
        QSignalBlocker b(m_cmbUsbAspFreq);
        m_cmbUsbAspFreq->setCurrentIndex(sel);
    } else if (m_usbAspMode) {
        m_usbAspMode = false;
        m_bitClockStack->setCurrentWidget(m_txtBitClock);
    }
}

// --- UI updates ---------------------------------------------------------

void MainWindow::regenerate()
{
    const QString display = CmdLine::generate(currentState()).display;
    m_txtCmdLine->setText(display);
    m_txtCmdLine->setToolTip(display);
}

void MainWindow::enableControls()
{
    const bool progOK = progPtr() != nullptr;
    m_btnDetect->setEnabled(progOK);

    const MCU *m = mcuPtr();
    const bool enable = (m != nullptr && progOK);
    m_btnFuseSelector->setEnabled(enable);
    m_btnWriteFuses->setEnabled(enable);
    m_btnReadFuses->setEnabled(enable);
    m_btnWriteLock->setEnabled(enable);
    m_btnReadLock->setEnabled(enable);
    m_btnProgram->setEnabled(enable);
    m_btnFlashGo->setEnabled(enable);
    m_btnEepromGo->setEnabled(enable);

    if (m) {
        const QStringList mt = m->memoryTypes();
        m_txtLFuse->setEnabled(mt.contains(QStringLiteral("lfuse")) || mt.contains(QStringLiteral("fuse")));
        m_txtHFuse->setEnabled(mt.contains(QStringLiteral("hfuse")));
        m_txtEFuse->setEnabled(mt.contains(QStringLiteral("efuse")));
    }
}

void MainWindow::updateMcuLabels()
{
    const MCU *m = mcuPtr();
    if (m) {
        m_lblFlashSize->setText(fileSizeFormat(m->flash()));
        m_lblEepromSize->setText(fileSizeFormat(m->eeprom()));
        memoryUsageBar(m_flashSize, m_txtFlashFile->text(), m_barFlash, m->flash(), false);
        memoryUsageBar(m_eepromSize, m_txtEepromFile->text(), m_barEeprom, m->eeprom(), false);
        m_lblSig->setText(m->signature().toUpper());
    } else {
        m_lblFlashSize->setText(QStringLiteral("-"));
        m_lblEepromSize->setText(QStringLiteral("-"));
        m_lblSig->setText(QStringLiteral("-"));
    }
}

void MainWindow::afterFlashEepromOperation()
{
    // Files can be created/changed by the operation (e.g. reading from the MCU):
    // recalculate occupied sizes and, if open, refresh the fuse summary window.
    refreshFileSize(true, true);
    refreshFileSize(false, true);
    if (m_fuseSummary && m_fuseSummary->isVisible())
        showFuseSummary();
}

void MainWindow::refreshFileSize(bool isFlash, bool logInfo)
{
    const QString location = isFlash ? m_txtFlashFile->text() : m_txtEepromFile->text();
    const int newSize = m_avrsize.size(location);
    int &cur = isFlash ? m_flashSize : m_eepromSize;
    if (newSize == cur)
        return;
    cur = newSize;
    const MCU *m = mcuPtr();
    if (!m)
        return;
    if (isFlash)
        memoryUsageBar(m_flashSize, location, m_barFlash, m->flash(), !logInfo);
    else
        memoryUsageBar(m_eepromSize, location, m_barEeprom, m->eeprom(), !logInfo);
}

void MainWindow::memoryUsageBar(int fileSize, const QString &location, UsageBar *bar, int availableSpace,
                                bool onlyRedraw)
{
    const bool outOfSpace = fileSize > availableSpace;

    if (!onlyRedraw && fileSize != AvrSize::INVALID && !location.isEmpty()) {
        const double perc = availableSpace > 0 ? (static_cast<double>(fileSize) / availableSpace * 100.0) : 0.0;
        const QString line = QStringLiteral("%1: %2 / %3 Bytes (%4%)%5")
                                 .arg(QFileInfo(location).fileName(), groupedNumber(fileSize),
                                      groupedNumber(availableSpace), QString::number(perc, 'f', 2),
                                      outOfSpace ? QStringLiteral(" [!]") : QString());
        m_log.write(line + QLatin1Char('\n'), outOfSpace ? LogColor::Error : LogColor::Normal);
    }

    bar->setUsage(fileSize, availableSpace, AvrSize::INVALID);
}

QString MainWindow::fileSizeFormat(int value)
{
    static const char *sizes[] = {"B", "KB", "MB", "GB"};
    double len = value;
    int order = 0;
    while (len >= 1024 && order + 1 < 4) {
        ++order;
        len /= 1024;
    }
    return QStringLiteral("%1 %2").arg(static_cast<int>(len)).arg(QLatin1String(sizes[order]));
}

QString MainWindow::groupedNumber(int value)
{
    return QLocale(QLocale::English).toString(value);
}

QString MainWindow::formatHexFuse(const QString &value)
{
    QString v = value.toUpper();
    v.remove(QLatin1String("0X"));
    while (v.size() < 2)
        v.prepend(QLatin1Char('0'));
    return QStringLiteral("0x") + v;
}

// --- Handlers -----------------------------------------------------------

void MainWindow::onControlChanged()
{
    if (m_loading)
        return;
    regenerate();
    enableControls();
}

void MainWindow::onProgrammerChanged()
{
    if (m_loading)
        return;
    const Programmer *p = progPtr();
    if (p && p->id.startsWith(QLatin1String("usbasp"))) {
        if (!m_usbAspMode) {
            m_oldBitClock = m_txtBitClock->text();
            m_usbAspMode = true;
            m_bitClockStack->setCurrentWidget(m_cmbUsbAspFreq);
            if (m_oldUsbFreqIndex < 0 || m_oldUsbFreqIndex >= m_cmbUsbAspFreq->count())
                m_oldUsbFreqIndex = 0;
            QSignalBlocker b(m_cmbUsbAspFreq);
            m_cmbUsbAspFreq->setCurrentIndex(m_oldUsbFreqIndex);
            m_txtBitClock->setText(usbAspFreqs().at(m_oldUsbFreqIndex).bitClock);
        }
    } else {
        if (m_usbAspMode) {
            m_oldUsbFreqIndex = m_cmbUsbAspFreq->currentIndex();
            m_txtBitClock->setText(m_oldBitClock);
            m_usbAspMode = false;
            m_bitClockStack->setCurrentWidget(m_txtBitClock);
        }
    }
    regenerate();
    enableControls();
}

void MainWindow::onMcuChanged()
{
    if (m_loading)
        return;
    updateMcuLabels();
    regenerate();
    enableControls();
}

void MainWindow::onUsbAspFreqChanged(int index)
{
    if (m_loading || index < 0 || !m_usbAspMode)
        return;
    m_txtBitClock->setText(usbAspFreqs().at(index).bitClock);
}

void MainWindow::onPresetChanged()
{
    if (m_loading)
        return;
    const PresetData *p = m_presets.findByName(m_cmbPresets->currentData().toString());
    if (p)
        loadPresetData(*p);
}

void MainWindow::onFlashOpChanged(const QString &op)
{
    m_flashOp = op;
    regenerate();
}

void MainWindow::onEepromOpChanged(const QString &op)
{
    m_eepromOp = op;
    regenerate();
}

void MainWindow::onBrowse(bool isFlash)
{
    const bool readMode = isFlash ? (m_flashOp == QLatin1String(kFileOpRead)) : (m_eepromOp == QLatin1String(kFileOpRead));
    const Language &lang = Language::instance();

    const QString hexName = lang.get(QStringLiteral("_BROWSE_FILTER_HEX"));
    const QString eepName = lang.get(QStringLiteral("_BROWSE_FILTER_EEP"));
    const QString allName = lang.get(QStringLiteral("_BROWSE_FILTER_ALL"));

    QList<QPair<QString, QString>> pairs;
    if (isFlash) {
        pairs << qMakePair(hexName, QStringLiteral("*.hex")) << qMakePair(eepName, QStringLiteral("*.eep"));
    } else {
        pairs << qMakePair(eepName, QStringLiteral("*.eep")) << qMakePair(hexName, QStringLiteral("*.hex"));
    }
    pairs << qMakePair(allName, QStringLiteral("*.*"));
    const QString filter = makeFilters(pairs);

    QString titleKey;
    if (isFlash)
        titleKey = readMode ? QStringLiteral("_BROWSE_SAVE_FLASH") : QStringLiteral("_BROWSE_OPEN_FLASH");
    else
        titleKey = readMode ? QStringLiteral("_BROWSE_SAVE_EEPROM") : QStringLiteral("_BROWSE_OPEN_EEPROM");
    const QString title = lang.get(titleKey);

    QLineEdit *edit = isFlash ? m_txtFlashFile : m_txtEepromFile;
    QString path = readMode ? QFileDialog::getSaveFileName(this, title, edit->text(), filter)
                            : QFileDialog::getOpenFileName(this, title, edit->text(), filter);
    if (!path.isEmpty()) {
        // When saving (reading from the MCU) append the default extension:
        // Flash -> .hex (Intel HEX), EEPROM -> .eep (raw binary).
        if (readMode && QFileInfo(path).suffix().isEmpty())
            path += isFlash ? QStringLiteral(".hex") : QStringLiteral(".eep");
        edit->setText(path);
    }
}

void MainWindow::onReadFuses()
{
    const MCU *m = mcuPtr();
    if (!m)
        return;

    QList<FuseLockType> types;
    const QStringList mt = m->memoryTypes();
    if (mt.contains(QStringLiteral("hfuse")))
        types << FuseLockType::Hfuse;
    if (mt.contains(QStringLiteral("lfuse")))
        types << FuseLockType::Lfuse;
    if (mt.contains(QStringLiteral("efuse")))
        types << FuseLockType::Efuse;
    if (mt.contains(QStringLiteral("fuse")))
        types << FuseLockType::Fuse;

    if (types.isEmpty()) {
        m_log.error(QStringLiteral("_NOSUPPORTEDFUSES"), {m->desc()});
        return;
    }

    m_log.writeLine(QStringLiteral("_READINGFUSES"));
    const CmdLine::Generated gen = CmdLine::generateReadFusesLock(currentState(), types);
    m_avrdude.runMemory(gen, [this, types](const QString &out, const QString &err, int) {
        handleReadFuseLockResult(types, out, err);
    });
}

void MainWindow::onReadLock()
{
    m_log.writeLine(QStringLiteral("_READINGLOCKBITS"));
    const QList<FuseLockType> types {FuseLockType::Lock};
    const CmdLine::Generated gen = CmdLine::generateReadFusesLock(currentState(), types);
    m_avrdude.runMemory(gen, [this, types](const QString &out, const QString &err, int) {
        handleReadFuseLockResult(types, out, err);
    });
}

void MainWindow::handleReadFuseLockResult(const QList<FuseLockType> &types, const QString &out,
                                          const QString &err)
{
    QString log = err.toLower();
    log.remove(QStringLiteral("error: cannot set sck period"));

    auto fail = [this, &err]() {
        m_log.error(QStringLiteral("_FUSELOCKREADFAIL"));
        m_log.writeLine();
        m_log.writeLine(err);
    };

    if (log.contains(QStringLiteral("error")) || log.contains(QStringLiteral("fail"))) {
        fail();
        return;
    }

    QStringList values = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    if (values.size() != types.size()) {
        fail();
        return;
    }

    for (int i = 0; i < types.size(); ++i) {
        const QString fuse = formatHexFuse(values.at(i).trimmed());
        switch (types.at(i)) {
        case FuseLockType::Hfuse:
            m_txtHFuse->setText(fuse);
            m_log.success(QStringLiteral("_READHFUSE"));
            break;
        case FuseLockType::Lfuse:
            m_txtLFuse->setText(fuse);
            m_log.success(QStringLiteral("_READLFUSE"));
            break;
        case FuseLockType::Efuse:
            m_txtEFuse->setText(fuse);
            m_log.success(QStringLiteral("_READEFUSE"));
            break;
        case FuseLockType::Fuse:
            m_txtLFuse->setText(fuse);
            m_log.success(QStringLiteral("_READFUSE"));
            break;
        case FuseLockType::Lock:
            m_txtLock->setText(fuse);
            m_log.success(QStringLiteral("_READLOCKBITS"));
            break;
        case FuseLockType::None:
            break;
        }
    }

}

QString MainWindow::formatDisplayName(const QString &formatId) const
{
    for (const FileFormat &f : fileFormats()) {
        if (f.id == formatId)
            return Language::instance().get(f.descKey);
    }
    return formatId;
}

bool MainWindow::validateFileBeforeRun(const CmdLineState &state, bool checkFlash, bool checkEeprom)
{
    struct Item {
        bool isFlash;
        QString file;
        QString format;
        QString operation;
    };
    QList<Item> items;
    if (checkFlash && !state.flashFile.isEmpty())
        items << Item{true, state.flashFile, state.flashFileFormat, state.flashFileOperation};
    if (checkEeprom && !state.eepromFile.isEmpty())
        items << Item{false, state.eepromFile, state.eepromFileFormat, state.eepromFileOperation};

    const MCU *mcu = mcuPtr();
    for (const Item &item : items) {
        // 1. Explicit format contradicts the file extension.
        QString expectedFormat;
        if (CmdLine::formatMismatch(item.format, item.file, !item.isFlash, &expectedFormat)) {
            const QString ext = QStringLiteral(".") + QFileInfo(item.file).suffix();
            const QString text = ui::trKey(
                QStringLiteral("_MISMATCH_FORMAT_TEXT"),
                {formatDisplayName(item.format), ext, formatDisplayName(expectedFormat)});
            if (!ui::messageConfirmText(this, QStringLiteral("_MISMATCH_FORMAT_TITLE"), text))
                return false;
        }

        // 2. Raw binary file larger than the MCU memory.
        const bool rawFormat =
            CmdLine::fileFormat(item.operation, item.format, item.file, !item.isFlash)
            == QLatin1String("r");
        const bool writing = item.operation == QLatin1String(kFileOpWrite)
                             || item.operation == QLatin1String(kFileOpVerify);
        const QFileInfo fi(item.file);
        if (rawFormat && writing && fi.isFile() && mcu) {
            const int capacity = item.isFlash ? mcu->flash() : mcu->eeprom();
            const qint64 fileSize = fi.size();
            if (capacity > 0 && fileSize > capacity) {
                const QString memName = item.isFlash ? QStringLiteral("Flash") : QStringLiteral("EEPROM");
                const QString text = ui::trKey(
                    QStringLiteral("_SIZE_EXCEED_TEXT"),
                    {memName, fi.fileName(), QString::number(fileSize), QString::number(capacity)});
                if (!ui::messageConfirmText(this, QStringLiteral("_SIZE_EXCEED_TITLE"), text))
                    return false;
            }
        }
    }
    return true;
}

bool MainWindow::confirmCriticalFuses(bool checkFuses, bool checkLock)
{
    const MCU *m = mcuPtr();
    if (!m || (!checkFuses && !checkLock))
        return true;

    const QList<FuseSafetyIssue> issues =
        checkFuseSafety(m_fuses, *m, checkFuses, checkLock, m_txtLFuse->text(), m_txtHFuse->text(),
                        m_txtEFuse->text(), m_txtLock->text());
    if (issues.isEmpty())
        return true;

    QStringList bitNames;
    QStringList consequences;
    const Language &lang = Language::instance();
    for (const FuseSafetyIssue &issue : issues) {
        if (!bitNames.contains(issue.bitName))
            bitNames << issue.bitName;
        const QString message = lang.get(issue.messageKey);
        if (!consequences.contains(message))
            consequences << message;
    }

    const QString text = ui::trKey(QStringLiteral("_CRITICAL_TEXT"),
                                   {bitNames.join(QStringLiteral(", ")),
                                    consequences.join(QStringLiteral("\n"))});
    return ui::messageConfirmText(this, QStringLiteral("_CRITICAL_TITLE"), text);
}

void MainWindow::onWriteFuses()
{
    if (!confirmCriticalFuses(true, false))
        return;
    m_log.writeLine(QStringLiteral("_WRITINGINGFUSES"));
    m_avrdude.runConsole(CmdLine::generateWriteFuses(currentState()));
}

void MainWindow::onWriteLock()
{
    if (!confirmCriticalFuses(false, true))
        return;
    m_log.writeLine(QStringLiteral("_WRITINGINGLOCKBITS"));
    m_avrdude.runConsole(CmdLine::generateWriteLock(currentState()));
}

void MainWindow::onFlashGo()
{
    const CmdLineState state = currentState();
    if (!validateFileBeforeRun(state, true, false))
        return;
    m_avrdude.runConsole(CmdLine::generateFlash(state),
                         [this](const QString &, const QString &, int) {
                             afterFlashEepromOperation();
                         });
}

void MainWindow::onEepromGo()
{
    const CmdLineState state = currentState();
    if (!validateFileBeforeRun(state, false, true))
        return;
    m_avrdude.runConsole(CmdLine::generateEEPROM(state),
                         [this](const QString &, const QString &, int) {
                             afterFlashEepromOperation();
                         });
}

void MainWindow::onProgram()
{
    const CmdLineState state = currentState();
    if (CmdLine::conflictingReadTargets(state)) {
        // Reading Flash and EEPROM into the same file: the second read would
        // overwrite the first result. Refuse to run.
        const QString fileName = QFileInfo(state.flashFile.trimmed()).fileName();
        m_log.error(QStringLiteral("_SAMEFILE_READ"), {fileName});
        ui::messageError(this, QStringLiteral("_SAMEFILE_READ"), {fileName});
        return;
    }
    if (!validateFileBeforeRun(state, true, true))
        return;
    if (!confirmCriticalFuses(state.setFuses, state.setLock))
        return;
    m_avrdude.runConsole(CmdLine::generate(state),
                         [this](const QString &, const QString &, int) {
                             afterFlashEepromOperation();
                         });
}

void MainWindow::onStop()
{
    if (m_avrdude.kill()) {
        m_log.writeLine();
        m_log.writeLine(QStringLiteral("_AVRDUDEKILLED"), LogColor::Error);
    }
}

void MainWindow::onDetect()
{
    const CmdLine::Generated gen = CmdLine::generateReadSig(currentState());
    m_avrdude.runMemory(gen, [this](const QString &out, const QString &err, int) {
        handleDetectResult(out, err);
    });
}

void MainWindow::handleDetectResult(const QString &out, const QString &err)
{
    Q_UNUSED(out);
    const QString signature = AvrdudeRunner::parseDetectedSignature(err);
    if (!signature.isEmpty()) {
        const QStringList hidden = m_settings.hiddenMCUs();
        MCU *found = nullptr;
        for (const auto &m : m_conf.mcus()) {
            if (m->hide(hidden))
                continue;
            if (m->signature() == signature && !m->ignoreOnDetect()) {
                found = m.get();
                break;
            }
        }
        if (found) {
            m_log.success(QStringLiteral("_DETECTSUCCESS"), {found->signature(), found->desc()});
            const int idx = m_cmbMcu->findData(found->id);
            if (idx >= 0)
                m_cmbMcu->setCurrentIndex(idx);
        } else {
            m_log.error(QStringLiteral("_UNKNOWNSIG"), {signature});
        }
    } else {
        m_log.warning(QStringLiteral("_DETECTFAIL"));
        m_log.writeLine();
        m_log.writeLine(err);
    }
}

void MainWindow::showFuseSummary()
{
    const MCU *m = mcuPtr();
    if (!m)
        return;

    const QString langId = Language::instance().currentLanguage();
    FuseMemoryUsage flashUsage;
    flashUsage.used = m_flashSize;
    flashUsage.file = m_txtFlashFile->text().trimmed();
    FuseMemoryUsage eepromUsage;
    eepromUsage.used = m_eepromSize;
    eepromUsage.file = m_txtEepromFile->text().trimmed();
    const QString body = decodeFuseSettings(*m, m_txtLFuse->text(), m_txtHFuse->text(),
                                            m_txtEFuse->text(), m_txtLock->text(), langId,
                                            flashUsage, eepromUsage);
    const QString title = ui::trKey(
        QStringLiteral("_TITLE_FUSESUMMARY"),
        {QStringLiteral("%1 (%2)").arg(m->desc(), m->id)});

    if (!m_fuseSummary)
        m_fuseSummary = new FuseSummaryDialog(this);
    m_fuseSummary->setSummary(title, body);
    m_fuseSummary->show();
    m_fuseSummary->raise();
    m_fuseSummary->activateWindow();
}

void MainWindow::onFuseSelector()
{
    const MCU *m = mcuPtr();
    if (!m)
        return;

    QStringList fuses {m_txtLFuse->text(), m_txtHFuse->text(), m_txtEFuse->text(), m_txtLock->text()};
    for (QString &f : fuses)
        f = QString(f).toLower().remove(QLatin1String("0x"));

    FuseSelectorDialog dlg(this, *m, m_fuses, fuses);
    if (dlg.exec() != QDialog::Accepted)
        return;

    const QStringList nf = dlg.newFuses();
    m_txtLFuse->setText(QStringLiteral("0x") + nf.at(0));
    m_txtHFuse->setText(QStringLiteral("0x") + nf.at(1));
    m_txtEFuse->setText(QStringLiteral("0x") + nf.at(2));
    m_txtLock->setText(QStringLiteral("0x") + nf.at(3));
}

void MainWindow::onOptions()
{
    OptionsDialog::Data initial;
    initial.toolTips = m_settings.toolTips();
    initial.usePreviousSettings = m_settings.usePreviousSettings();
    initial.avrdudeLocation = m_settings.avrdudeLoc();
    initial.avrdudeConfLocation = m_settings.avrdudeConfLoc();
    initial.avrSizeLocation = m_settings.avrSizeLoc();
    initial.language = m_settings.language();
    initial.hiddenProgrammers = m_settings.hiddenProgrammers();
    initial.hiddenMCUs = m_settings.hiddenMCUs();

    QList<const Programmer *> progs;
    for (const auto &p : m_conf.programmers())
        progs << p.get();
    QList<const MCU *> mcus;
    for (const auto &m : m_conf.mcus())
        mcus << m.get();

    OptionsDialog dlg(this, progs, mcus, initial);
    if (dlg.exec() != QDialog::Accepted)
        return;

    const OptionsDialog::Data r = dlg.result();
    const bool changedAvrdudeLoc = m_settings.avrdudeLoc() != r.avrdudeLocation;
    const bool changedConfLoc = m_settings.avrdudeConfLoc() != r.avrdudeConfLocation;
    const bool changedAvrSizeLoc = m_settings.avrSizeLoc() != r.avrSizeLocation;

    m_settings.setToolTips(r.toolTips);
    m_settings.setUsePreviousSettings(r.usePreviousSettings);
    m_settings.setAvrdudeLoc(r.avrdudeLocation);
    m_settings.setAvrdudeConfLoc(r.avrdudeConfLocation);
    m_settings.setAvrSizeLoc(r.avrSizeLocation);
    m_settings.setLanguage(r.language);
    m_settings.setHiddenProgrammers(r.hiddenProgrammers);
    m_settings.setHiddenMCUs(r.hiddenMCUs);

    const bool languageChanged = initial.language != r.language;
    if (languageChanged)
        reloadLanguage(); // applies the selected language to the whole UI at once

    applyTooltips();

    if (changedAvrdudeLoc || changedConfLoc)
        reloadAvrdude();

    updateProgMcuCombos();

    if (changedAvrSizeLoc) {
        loadAvrSize();
        refreshFileSize(true, true);
        refreshFileSize(false, true);
    }
}

void MainWindow::onAbout()
{
    AboutDialog dlg(this);
    dlg.exec();
}

void MainWindow::onPresetManager()
{
    const QString currentName = m_cmbPresets->currentData().toString();
    PresetManagerDialog dlg(this, m_presets, makePresetData(QString()), m_log);
    dlg.exec();
    refreshPresetCombo(currentName);
}

void MainWindow::onFuseSettingsLink()
{
    const MCU *m = mcuPtr();
    QString url = QStringLiteral("https://www.engbedded.com/fusecalc");
    if (m) {
        QString param = QStringLiteral("?P=") + m->desc();
        const QStringList mt = m->memoryTypes();
        if (mt.contains(QStringLiteral("fuse")) && !m_txtLFuse->text().isEmpty())
            param += QStringLiteral("&V_BYTE0=") + m_txtLFuse->text();
        if (mt.contains(QStringLiteral("lfuse")) && !m_txtLFuse->text().isEmpty())
            param += QStringLiteral("&V_LOW=") + m_txtLFuse->text();
        if (mt.contains(QStringLiteral("hfuse")) && !m_txtHFuse->text().isEmpty())
            param += QStringLiteral("&V_HIGH=") + m_txtHFuse->text();
        if (mt.contains(QStringLiteral("efuse")) && !m_txtEFuse->text().isEmpty())
            param += QStringLiteral("&V_EXTENDED=") + m_txtEFuse->text();
        param += QStringLiteral("&O_HEX=Apply+values");
        url += param;
    }
    QDesktopServices::openUrl(QUrl(url));
}

void MainWindow::refreshPortList()
{
    const QString current = m_cmbPort->currentText();
    m_cmbPort->blockSignals(true);
    m_cmbPort->clear();
    m_cmbPort->addItem(QString());

    const QStringList prefixes {QStringLiteral("ttyS"), QStringLiteral("ttyUSB"),
                                QStringLiteral("ttyACM"), QStringLiteral("lp")};
    const QStringList names =
        QDir(QStringLiteral("/dev"))
            .entryList(QDir::AllEntries | QDir::System | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &n : names) {
        for (const QString &pre : prefixes) {
            if (n.startsWith(pre)) {
                m_cmbPort->addItem(QStringLiteral("/dev/") + n);
                break;
            }
        }
    }
    m_cmbPort->setEditText(current);
    m_cmbPort->blockSignals(false);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_settings.usePreviousSettings())
        m_settings.setPreviousSettings(makePresetData(QString()));
    else
        m_settings.setPreviousSettings(PresetData());

    const QRect g = isMaximized() ? normalGeometry() : geometry();
    m_settings.setWindowRect(g.topLeft(), g.size());

    if (!m_settings.sync()) {
        ui::messageErrorRaw(this, ui::trKey(QStringLiteral("_XMLWRITEERROR"),
                                            {QStringLiteral("configuration"),
                                             QStringLiteral("cannot write settings")}));
    }
    QMainWindow::closeEvent(event);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_gbFlash || watched == m_gbEeprom) {
        if (event->type() == QEvent::DragEnter) {
            auto *de = static_cast<QDragEnterEvent *>(event);
            if (de->mimeData()->hasUrls()) {
                de->acceptProposedAction();
                return true;
            }
        } else if (event->type() == QEvent::Drop) {
            auto *de = static_cast<QDropEvent *>(event);
            const QList<QUrl> urls = de->mimeData()->urls();
            if (!urls.isEmpty()) {
                const QString file = urls.first().toLocalFile();
                if (!file.isEmpty()) {
                    if (watched == m_gbFlash)
                        m_txtFlashFile->setText(file);
                    else
                        m_txtEepromFile->setText(file);
                }
            }
            return true;
        }
    }

    if (watched == m_lblFuseLink && event->type() == QEvent::MouseButtonRelease) {
        onFuseSettingsLink();
        return true;
    }

    if (event->type() == QEvent::Enter || event->type() == QEvent::Leave) {
        const auto it = m_tooltipData.constFind(watched);
        if (it != m_tooltipData.constEnd()) {
            if (event->type() == QEvent::Enter)
                setStatusHint(Language::instance().get(it.value()));
            else
                setStatusHint(QString());
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

} // namespace avrprogqt
