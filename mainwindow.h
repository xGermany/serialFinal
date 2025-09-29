#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDebug>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QKeyEvent>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QStatusBar>
#include <QTextStream>
#include <QThread>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

#include "scriptparser.h"



#include "commandslistview.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    bool handleKeyPress(QKeyEvent *event);
    void onConnectClicked();
    void onDisconnectClicked();
    void onPortChanged(const QString &port);
    void onSpeedChanged(const QString &speed);
    void onLogToFileToggled(bool enabled);

    void sendToSerial(const QString &data);
    void sendBreak();
    void onDataReceived();
    QString processCiscoOutput(const QString &data);
    void handleSerialError(QSerialPort::SerialPortError error);

    // Script handling methods
    void openScriptFile();
    void viewScript();
    void runScript();
    void stopScript();
    void pauseScript();
    void executeNextScriptCommand();
    void onScriptPaused();
    void onScriptStopped();
    void onCommandViewHidden();

    void executeBodyCommand(const QString &cmdStr);
    void executeWatchdogCommands();
    void handleWatchdogTimeout();


private:
    void setupUI();
    void setupToolbar();
    void setupStatusBar();
    void setupSerial(const QString &portName, int baudRate);
    void setupScriptHandling();
    void refreshPortList();
    void appendToTerminal(const QString &text);
    void logToFile(const QString &message);
    QSerialPort *serialPort;
    QPlainTextEdit *terminal;
    QString receivedBuffer;
    QString currentLine;

    // UI Components
    QComboBox *portComboBox;
    QComboBox *speedComboBox;
    QAction *connectAction;
    QAction *disconnectAction;
    QAction *logToFileAction;
    QLabel *statusLabel;
    QLabel *scriptStatusLabel;

    // Script handling
    ScriptParser *scriptParser;
    QTimer *scriptTimer;
    QTimer *watchdogTimer;
    QElapsedTimer elapsedTimer;
    bool scriptRunning = false;
    bool watchdogActive = false;
    QString watchdogPattern;
    QStringList watchdogPatterns;
    QStringList watchdogBodyCommands;
    int watchdogTimeout = 15;
    int currentWatchdogCommandIndex = 0;

    // Command view
    CommandsListView *currentCommandView = nullptr;

    // Logging
    QFile logFile;
    QString currentScriptName;
    bool loggingEnabled = false;


};
#endif // MAINWINDOW_H
