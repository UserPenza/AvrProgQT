// AvrProgQT - a Qt 6 port of AVRDUDESS 2.20
// Copyright (C) 2026, AvrProgQT contributors
// Based on AVRDUDESS by Zak Kemble (GPL v3)
#pragma once

#include "core/AvrdudeConf.h"
#include "core/AvrdudeRunner.h"
#include "core/AvrSize.h"
#include "core/CmdLine.h"
#include "core/Fuses.h"
#include "core/Presets.h"
#include "core/Settings.h"

#include <QHash>
#include <QMainWindow>
#include <QVector>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QRadioButton;
class QStackedWidget;

namespace avrprogqt {

class Log;
class UsageBar;
class FuseSummaryDialog;

// Port of Form1.cs (main window).
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(Log &log, Settings &settings, const QString &presetToLoad, bool echoLogToStdout = false,
               QWidget *parent = nullptr);

    // Diagnostics summary used by tests/smoke scripts.
    QString summary() const;

    // Reloads translations from settings.language() and re-applies them to the UI.
    void reloadLanguage();

    // Loads configuration, avrdude.conf, presets, etc. Call after show().
    void startup();

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct FileFormat {
        QString id;
        QString descKey;
    };
    struct UsbAspFreq {
        QString name;
        QString bitClock;
        int freq = 0;
    };

    static const QVector<FileFormat> &fileFormats();
    static const QVector<UsbAspFreq> &usbAspFreqs();

    // --- UI construction ---
    void buildUi();
    void buildTooltips();
    void applyTooltips();
    void connectSignals();
    void setWindowTitleWithVersion();
    void showLoadingOverlay();
    void hideLoadingOverlay();

    // --- Data loading ---
    void reloadAvrdude();
    void loadAvrSize();
    void updateProgMcuCombos();
    void reloadPresets();
    void selectInitialPreset();
    void refreshPresetCombo(const QString &selectName);
    void refreshFileFormatCombos();
    void applyFixedWindowSize();
    void restoreWindowPosition();
    void updateStatusBarAlignment();
    void setStatusHint(const QString &text);

    // --- Current state ---
    Programmer *progPtr() const;
    MCU *mcuPtr() const;
    QString progId() const;
    QString mcuId() const;
    CmdLineState currentState() const;
    PresetData makePresetData(const QString &name) const;
    void loadPresetData(const PresetData &item);

    // --- UI updates ---
    void regenerate();
    void enableControls();
    void updateMcuLabels();
    void refreshFileSize(bool isFlash, bool logInfo);
    void afterFlashEepromOperation();
    void memoryUsageBar(int fileSize, const QString &location, UsageBar *bar, int availableSpace,
                        bool onlyRedraw);
    void applyUsbAspMode(bool fromPreset);

    // --- Handlers ---
    void onControlChanged();
    void onProgrammerChanged();
    void onMcuChanged();
    void onUsbAspFreqChanged(int index);
    void onPresetChanged();
    void onFlashOpChanged(const QString &op);
    void onEepromOpChanged(const QString &op);
    void onBrowse(bool isFlash);
    void onReadFuses();
    void onReadLock();
    void onWriteFuses();
    void onWriteLock();
    void onFlashGo();
    void onEepromGo();
    void onProgram();
    void onStop();
    void onDetect();
    void onFuseSelector();
    void onOptions();
    void onAbout();
    void onPresetManager();
    void onFuseSettingsLink();
    void refreshPortList();
    void handleReadFuseLockResult(const QList<FuseLockType> &types, const QString &out, const QString &err);
    void handleDetectResult(const QString &out, const QString &err);
    bool confirmCriticalFuses(bool checkFuses, bool checkLock);
    bool validateFileBeforeRun(const CmdLineState &state, bool checkFlash, bool checkEeprom);
    QString formatDisplayName(const QString &formatId) const;
    void showFuseSummary();

    // --- Helpers ---
    static QString fileSizeFormat(int value);
    static QString groupedNumber(int value);
    static QString formatHexFuse(const QString &value);

    Log &m_log;
    Settings &m_settings;
    bool m_echoLog = false;

    AvrdudeConf m_conf;
    AvrdudeRunner m_avrdude;
    AvrSize m_avrsize;
    Presets m_presets;
    FusesList m_fuses;

    QString m_presetToLoad;
    bool m_loading = false;
    QString m_flashOp = QStringLiteral("w");
    QString m_eepromOp = QStringLiteral("w");
    int m_flashSize = AvrSize::INVALID;
    int m_eepromSize = AvrSize::INVALID;
    QString m_oldBitClock;
    int m_oldUsbFreqIndex = 0;
    bool m_usbAspMode = false;

    QHash<QObject *, QString> m_tooltipData;

    // widgets
    QLabel *m_loadingLabel = nullptr;

    QGroupBox *m_gbPresets = nullptr;
    QComboBox *m_cmbPresets = nullptr;
    QPushButton *m_btnPresetMgr = nullptr;
    QPushButton *m_btnOptions = nullptr;
    QPushButton *m_btnAbout = nullptr;

    QGroupBox *m_gbProgrammer = nullptr;
    QComboBox *m_cmbProg = nullptr;
    QComboBox *m_cmbPort = nullptr;
    QLineEdit *m_txtBaudRate = nullptr;
    QLineEdit *m_txtBitClock = nullptr;
    QComboBox *m_cmbUsbAspFreq = nullptr;
    QStackedWidget *m_bitClockStack = nullptr;
    QPushButton *m_btnDetect = nullptr;

    QGroupBox *m_gbMcu = nullptr;
    QComboBox *m_cmbMcu = nullptr;
    QLabel *m_lblFlashSize = nullptr;
    QLabel *m_lblEepromSize = nullptr;
    QLabel *m_lblSig = nullptr;

    QGroupBox *m_gbFlash = nullptr;
    QLineEdit *m_txtFlashFile = nullptr;
    QPushButton *m_btnFlashBrowse = nullptr;
    UsageBar *m_barFlash = nullptr;
    QComboBox *m_cmbFlashFormat = nullptr;
    QRadioButton *m_rbFlashWrite = nullptr;
    QRadioButton *m_rbFlashRead = nullptr;
    QRadioButton *m_rbFlashVerify = nullptr;
    QPushButton *m_btnFlashGo = nullptr;

    QGroupBox *m_gbEeprom = nullptr;
    QLineEdit *m_txtEepromFile = nullptr;
    QPushButton *m_btnEepromBrowse = nullptr;
    UsageBar *m_barEeprom = nullptr;
    QComboBox *m_cmbEepromFormat = nullptr;
    QRadioButton *m_rbEepromWrite = nullptr;
    QRadioButton *m_rbEepromRead = nullptr;
    QRadioButton *m_rbEepromVerify = nullptr;
    QPushButton *m_btnEepromGo = nullptr;

    QGroupBox *m_gbFuseLock = nullptr;
    QLineEdit *m_txtLFuse = nullptr;
    QLineEdit *m_txtHFuse = nullptr;
    QLineEdit *m_txtEFuse = nullptr;
    QLineEdit *m_txtLock = nullptr;
    QCheckBox *m_cbSetFuses = nullptr;
    QCheckBox *m_cbSetLock = nullptr;
    QPushButton *m_btnReadFuses = nullptr;
    QPushButton *m_btnWriteFuses = nullptr;
    QPushButton *m_btnReadLock = nullptr;
    QPushButton *m_btnWriteLock = nullptr;
    QPushButton *m_btnFuseSelector = nullptr;
    QPushButton *m_btnFuseInfo = nullptr;
    FuseSummaryDialog *m_fuseSummary = nullptr;
    QLabel *m_lblFuseLink = nullptr;

    QGroupBox *m_gbOptions = nullptr;
    QCheckBox *m_cbForce = nullptr;
    QCheckBox *m_cbNoVerify = nullptr;
    QCheckBox *m_cbDisableFlashErase = nullptr;
    QCheckBox *m_cbEraseFlashEEPROM = nullptr;
    QCheckBox *m_cbDoNotWrite = nullptr;
    QComboBox *m_cmbVerbose = nullptr;
    QPushButton *m_btnProgram = nullptr;
    QPushButton *m_btnForceStop = nullptr;

    QGroupBox *m_gbAdditional = nullptr;
    QLineEdit *m_txtAdditional = nullptr;

    QLineEdit *m_txtCmdLine = nullptr;
    QPlainTextEdit *m_console = nullptr;
    QWidget *m_statusContainer = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_tooltipLabel = nullptr;
};

} // namespace avrprogqt
