#include "mainwindow.h"

#include "commandslistview.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUI();
    setupSerial("/dev/ttyS0",9600);
    setupScriptHandling();
}

void MainWindow::setupUI() {

    setWindowTitle("Serial Terminal");
    resize(1000, 700);
    setupToolbar();
    QWidget *centralWidget = new QWidget;
    setCentralWidget(centralWidget);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(0, 0, 0, 0);

    // Single QTextEdit for everything
    terminal = new QPlainTextEdit;
    terminal->setFont(QFont("Consolas", 12));
    terminal->setStyleSheet("QPlainTextEdit {"
                            "background-color: #000000;"
                            "color: #00ff00;"
                            "border: none;"
                            "}");
    terminal->setReadOnly(false);
    terminal->setCursorWidth(2);
    // Install event filter to capture all key presses
    terminal->installEventFilter(this);
    layout->addWidget(terminal);

    terminal->setFocus();

    // Create menu bar
    QMenuBar *menuBar = new QMenuBar(this);
    setMenuBar(menuBar);

    // Create File menu
    QMenu *fileMenu = menuBar->addMenu("&File");

    // Add Open Script action
    QAction *openScriptAction = new QAction("&Open Script", this);
    openScriptAction->setShortcut(QKeySequence("Alt+F"));
    fileMenu->addAction(openScriptAction);
    connect(openScriptAction, &QAction::triggered, this,
            &MainWindow::openScriptFile);

    // Add Run Script action
    QAction *runScriptAction = new QAction("&Run Script", this);
    runScriptAction->setShortcut(QKeySequence("Alt+R"));
    fileMenu->addAction(runScriptAction);
    connect(runScriptAction, &QAction::triggered, this,
            &MainWindow::runScript);

    // Add Run Script action
    QAction *viewScriptAction = new QAction("&View Script", this);
    viewScriptAction->setShortcut(QKeySequence("Alt+V"));
    fileMenu->addAction(viewScriptAction);
    connect(viewScriptAction, &QAction::triggered, this,
            &MainWindow::viewScript);

    // Add Stop Script action
    QAction *stopScriptAction = new QAction("&Stop Script", this);
    stopScriptAction->setShortcut(QKeySequence("Alt+S"));
    fileMenu->addAction(stopScriptAction);
    connect(stopScriptAction, &QAction::triggered, this,
            &MainWindow::stopScript);
}
void MainWindow::setupToolbar() {
    QToolBar *toolbar = addToolBar("Main Toolbar");

    // Script controls
    toolbar->addAction(QIcon(":/icons/run.png"), "Run Script", this,
                       &MainWindow::runScript);
    toolbar->addAction(QIcon(":/icons/stop.png"), "Stop Script", this,
                       &MainWindow::stopScript);
    toolbar->addAction(QIcon(":/icons/open.png"), "Open Script", this,
                       &MainWindow::openScriptFile);

    // Serial controls
    toolbar->addSeparator();
    // toolbar->addAction(QIcon(":/icons/connect.png"), "Connect", this,
    // &SerialTerminal::setupSerial);
    // toolbar->addAction(QIcon(":/icons/disconnect.png"), "Disconnect", this,
    // &SerialTerminal::disconnectSerial);
}
void MainWindow::setupSerial(const QString &portName, int baudRate) {
    serialPort = new QSerialPort(this);
    serialPort->setPortName(portName);
    serialPort->setBaudRate(baudRate);
    serialPort->setDataBits(QSerialPort::Data8);
    serialPort->setParity(QSerialPort::NoParity);
    serialPort->setStopBits(QSerialPort::OneStop);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);

    connect(serialPort, &QSerialPort::readyRead, this,
            &MainWindow::onDataReceived);
    connect(serialPort, &QSerialPort::errorOccurred, this,
            &MainWindow::handleSerialError);

    if (serialPort->open(QIODevice::ReadWrite)) {
        appendToTerminal(
            QString("Connected to %1 @ %2 bps\n").arg(portName).arg(baudRate));
    } else {
        appendToTerminal(QString("Failed to open %1: %2\n")
                             .arg(portName)
                             .arg(serialPort->errorString()));
        QTimer::singleShot(3000, this, [this]() { QApplication::quit(); });
    }
}
void MainWindow::setupScriptHandling() {
    scriptParser = new ScriptParser(this);

    // Timer for script execution
    scriptTimer = new QTimer(this);
    connect(scriptTimer, &QTimer::timeout, this,
            &MainWindow::executeNextScriptCommand);

    // Timer for watchdog
    watchdogTimer = new QTimer(this);
    connect(watchdogTimer, &QTimer::timeout, this,
            &MainWindow::handleWatchdogTimeout);
}
void MainWindow::appendToTerminal(const QString &text) {
    terminal->moveCursor(QTextCursor::End);
    terminal->insertPlainText(text);
    terminal->moveCursor(QTextCursor::End);

    const int MAX_BLOCKS = 1000; // keep last 1000 lines
    if (terminal->blockCount() > MAX_BLOCKS) {
        QTextCursor cursor(terminal->document());
        cursor.movePosition(QTextCursor::Start);
        cursor.select(QTextCursor::BlockUnderCursor);
        cursor.removeSelectedText();
        cursor.deleteChar(); // remove newline
    }

    // terminal->ensureCursorVisible();
    terminal->update();
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    if (obj == terminal && event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        return handleKeyPress(keyEvent);
    }
    return QMainWindow::eventFilter(obj, event);
}

bool MainWindow::handleKeyPress(QKeyEvent *event) {
    if (!serialPort->isOpen()) {
        return true; // Block input when not connected
    }

    int key = event->key();
    QString text = event->text();

    // Handle Alt+F for file selection
    if (event->modifiers() & Qt::AltModifier && key == Qt::Key_F) {
        openScriptFile();
        return true;
    }

    // Handle Enter/Return
    if (key == Qt::Key_Return || key == Qt::Key_Enter) {
        sendToSerial("\r");
        currentLine.clear();
        return true;
    }
    // Handle Backspace
    if (key == Qt::Key_Backspace) {
        if (!currentLine.isEmpty()) {
            currentLine.chop(1);
            // Proper backspace handling in terminal
            QTextCursor cursor = terminal->textCursor();
            cursor.deletePreviousChar();
            // Also send backspace to serial
            sendToSerial(
                "\x08 \x08"); // Backspace, space, backspace (clears the character)
        }
        return true;
    }
    // Handle Tab (Cisco command completion)
    if (key == Qt::Key_Tab) {
        sendToSerial(currentLine + "\t");
        return true;
    }
    // Handle question mark (Cisco help)
    if (text == "?") {
        sendToSerial(text);
        return true;
    }
    // Handle Alt+C (break)
    if (event->modifiers() & Qt::AltModifier && key == Qt::Key_C) {
        sendBreak();
        return true;
    }
    // Handle printable characters
    if (!text.isEmpty() && text[0].isPrint()) {
        currentLine += text;
        sendToSerial(text);
        return true;
    }

    return true; // Block other keys
}

void MainWindow::sendToSerial(const QString &data) {
    if (serialPort->isOpen()) {
        serialPort->write(data.toLocal8Bit());
    }
}
void MainWindow::sendBreak() {
    if (serialPort->isOpen()) {
        serialPort->setBreakEnabled(true);
        QTimer::singleShot(250, this,
                           [this]() { serialPort->setBreakEnabled(false); });
        appendToTerminal("^C\n");
    }
}
void MainWindow::onDataReceived() {
    if (!serialPort->isOpen())
        return;

    QString newData = QString::fromUtf8(serialPort->readAll());

    // Process and display immediately for smooth flow
    QString processedData = processCiscoOutput(newData);

    if (!processedData.isEmpty()) {
        appendToTerminal(processedData);

        // Check for watchdog pattern if active
        if (watchdogActive) {
            receivedBuffer += processedData;

            if (receivedBuffer.length() > 2000) {
                receivedBuffer = receivedBuffer.right(1000);
            }
            // Check for watchdog patterns
            bool patternFound = false;

            if (!watchdogPattern.isEmpty()) {
                // Single pattern
                if (receivedBuffer.contains(watchdogPattern, Qt::CaseInsensitive)) {
                    patternFound = true;
                }
            } else if (!watchdogPatterns.isEmpty()) {
                // Multiple patterns (array)
                for (const QString &pattern : watchdogPatterns) {
                    if (receivedBuffer.contains(pattern, Qt::CaseInsensitive)) {
                        patternFound = true;
                        break;
                    }
                }
            }

            if (patternFound) {
                // Pattern found, execute watchdog body
                watchdogTimer->stop();
                watchdogActive = false;

                scriptTimer->stop();
                QTimer::singleShot(watchdogTimeout * 1000, this, [this]() {
                    if (scriptRunning) {
                        scriptTimer->start();
                    }
                });
                // Execute watchdog body commands
                executeWatchdogCommands();
            }
        }
    }
}
QString MainWindow::processCiscoOutput(const QString &data) {
    QString processed = data;

    // Handle different line endings but preserve the flow
    // Don't combine all \r\n into \n as this preserves the natural flow
    processed.replace("\r\n", "\n");
    processed.replace("\r", "\n");

    // Handle backspace characters (ASCII 8) for command editing
    while (processed.contains('\b')) {
        int pos = processed.indexOf('\b');
        if (pos > 0) {
            processed.remove(pos - 1,
                             2); // Remove char before backspace and backspace itself
        } else {
            processed.remove(pos, 1); // Just remove backspace at start
        }
    }

    // Handle tab characters - convert to spaces for display
    processed.replace('\t', "    ");

    return processed;
}
void MainWindow::handleSerialError(QSerialPort::SerialPortError error) {
    if (error != QSerialPort::NoError) {
        appendToTerminal(
            QString("Serial Error: %1\n").arg(serialPort->errorString()));
    }
}
// Script handling methods
void MainWindow::openScriptFile() {
    QString fileName = QFileDialog::getOpenFileName(
        this, "Open Wafi Script File", "", "Wafi Script Files (*.wafi);;");
    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error",
                              "Could not open file: " + file.errorString());
        return;
    }

    QTextStream in(&file);
    QString scriptContent = in.readAll();
    file.close();

    if (scriptParser->parseScript(scriptContent)) {

        appendToTerminal(QString("[SCRIPT] Loaded script from %1").arg(fileName));
        sendToSerial("\r");
    } else {
        appendToTerminal(QString("\n[SCRIPT] Error parsing script: %1\n")
                             .arg(scriptParser->lastError));
    }
}
void MainWindow::viewScript() {
    // Check if window exists and is visible
    if (currentCommandView && !currentCommandView->isHidden()) {
        // Window exists - bring to front
        currentCommandView->raise();
        currentCommandView->activateWindow();

        // Optional: Refresh the command list if script changed
        QStringList commandStrings;
        for (const ScriptCommand &cmd : scriptParser->commands) {
            QString cmdStr = QString("Line %1: %2 %3")
                                 .arg(cmd.lineNumber)
                                 .arg(cmd.rawCommand)
                                 .arg(cmd.parameter);
            commandStrings.append(cmdStr);
        }

        return;
    }

    // Window doesn't exist or was closed - create new one
    if (scriptParser->commands.isEmpty()) {
        appendToTerminal("\n[SCRIPT] No script loaded\n");
        return;
    }

    QStringList commandStrings;
    for (const ScriptCommand &cmd : scriptParser->commands) {
        QString cmdStr = QString("Line %1: %2 %3")
                             .arg(cmd.lineNumber)
                             .arg(cmd.rawCommand)
                             .arg(cmd.parameter);
        commandStrings.append(cmdStr);
    }

    // If pointer exists but window is hidden (closed), delete it first
    if (currentCommandView) {
        currentCommandView->deleteLater();
        currentCommandView = nullptr;
    }

    currentCommandView = new CommandsListView(commandStrings, this);
    currentCommandView->setAttribute(Qt::WA_DeleteOnClose);

    connect(currentCommandView, &CommandsListView::destroyed, this, [this]() {
        currentCommandView = nullptr;
        appendToTerminal("\n[SCRIPT] Command view closed\n");
    });

    connect(currentCommandView, &CommandsListView::pauseScriptRequested, this,
            &MainWindow::onScriptPaused);
    connect(currentCommandView, &CommandsListView::stopScriptRequested, this,
            &MainWindow::onScriptStopped);

    currentCommandView->show();
    appendToTerminal("\n[SCRIPT] Command view opened\n");
}
void MainWindow::runScript() {
    if (scriptParser->commands.isEmpty()) {
        appendToTerminal("\n[SCRIPT] No script loaded\n");
        return;
    }

    scriptRunning = true;
    scriptParser->currentCommandIndex = 0;

    // Start the script timer
    scriptTimer->start();
}
void MainWindow::stopScript() {
    if (scriptRunning) {
        scriptRunning = false;
        scriptTimer->stop();

        if (watchdogActive) {
            watchdogActive = false;
            watchdogTimer->stop();
        }

        appendToTerminal("\n[SCRIPT] Script execution stopped\n");
    }
}
void MainWindow::executeNextScriptCommand() {
    if (!scriptRunning || !scriptParser->hasNextCommand()) {
        if (scriptRunning) {
            scriptRunning = false;
            scriptTimer->stop();
        }
        return;
    }

    ScriptCommand cmd = scriptParser->getNextCommand();
    if (currentCommandView) {
        currentCommandView->highlightCurrentLine(cmd.lineNumber -
                                                 1); // Convert to 0-based index
    }
    QString parameter = scriptParser->resolveVariables(cmd.parameter);

    switch (cmd.type) {
    case ScriptCommand::MsgBox:
        QMessageBox::information(this, "", "[SCRIPT] : " + parameter);
        break;

    case ScriptCommand::Pause: {
        bool ok;
        int delay = parameter.toInt(&ok);
        if (ok && delay > 0) {
            scriptTimer->stop();
            QTimer::singleShot(delay * 1000, this, [this]() {
                if (scriptRunning) {
                    scriptTimer->start();
                }
            });
        }
        break;
    }

    case ScriptCommand::SendLine:
        if (parameter.isEmpty()) {
            sendToSerial("\r");
        } else {
            sendToSerial(parameter + "\r");
        }
        break;

    case ScriptCommand::SendBreak:
        sendBreak();
        break;

    case ScriptCommand::WatchDog: {
        // Start watchdog

        receivedBuffer.clear();
        watchdogActive = true;
        // Set watchdog pattern
        if (parameter.startsWith("$")) {
            QString varName = parameter.mid(1);
            if (scriptParser->variables.contains(varName)) {
                ScriptVariable var = scriptParser->variables[varName];
                if (var.type == ScriptVariable::Array) {
                    watchdogPattern = QString();
                    watchdogPatterns = var.arrayValue;
                } else {
                    watchdogPattern = var.toString();
                    watchdogPatterns.clear();
                }
            }
        } else {
            watchdogPattern = parameter;
            watchdogPatterns.clear();
        }

        // Set timeout
        if (scriptParser->variables.contains("timeOut")) {
            watchdogTimeout = scriptParser->variables["timeOut"].intValue;
        }

        // Store watchdog body commands
        watchdogBodyCommands = cmd.bodyCommands;
        currentWatchdogCommandIndex = 0;

        // Start watchdog timer
        watchdogTimer->start(watchdogTimeout * 1000);
        elapsedTimer.start();

        scriptTimer->stop();
        QTimer::singleShot(watchdogTimeout * 1000, this, [this]() {
            if (scriptRunning) {
                scriptTimer->start();
            }
        });

        break;
    }

    case ScriptCommand::If: {
        bool condition = false;

        if (parameter == "true") {
            condition = true;
        } else if (parameter == "false") {
            condition = false;
        } else if (parameter.startsWith("$")) {
            QString varName = parameter.mid(1);
            if (scriptParser->variables.contains(varName)) {
                condition = scriptParser->variables[varName].toBool();
            }
        }

        if (condition) {
            // Execute if body commands
            for (const QString &bodyCmd : cmd.bodyCommands) {
                // Parse and execute each command in the body
                executeBodyCommand(bodyCmd);
            }
        }
        break;
    }

    case ScriptCommand::Goto: {
        if (parameter.startsWith("@")) {
            scriptParser->jumpToLabel(parameter);
        }
        break;
    }

    case ScriptCommand::Insert: {
        QString fileName = parameter.trimmed();
        QFile file(fileName);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            while (!in.atEnd()) {
                QString line = in.readLine();
                sendToSerial(line + "\r");
                QThread::msleep(200); // Small delay between lines
            }
            file.close();
        } else {
            appendToTerminal(QString("\n[SCRIPT] Error opening file %1: %2\n")
                                 .arg(fileName)
                                 .arg(file.errorString()));
        }
        break;
    }

    case ScriptCommand::Flush:
        scriptRunning = false;
        scriptTimer->stop();
        if (watchdogActive) {
            watchdogActive = false;
            watchdogTimer->stop();
        }
        break;

    default:
        appendToTerminal(
            QString("\n[SCRIPT] Unknown command: %1\n").arg(cmd.rawCommand));
        break;
    }
}

void MainWindow::executeBodyCommand(const QString &cmdStr) {
    // Parse the command
    QStringList cmdParts =
        cmdStr.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (cmdParts.isEmpty()) {
        return;
    }

    QString cmdName = cmdParts[0];
    QString parameter;
    if (cmdParts.size() > 1) {
        parameter = cmdParts.mid(1).join(" ");
    }

    // Resolve variables in parameter
    parameter = scriptParser->resolveVariables(parameter);

    ScriptCommand::Type cmdType = ScriptCommand::commandTypeFromString(cmdName);

    switch (cmdType) {
    case ScriptCommand::MsgBox:
        QMessageBox::information(this, "", "[SCRIPT] : " + parameter);
        break;

    case ScriptCommand::SendLine:
        if (parameter.isEmpty()) {
            sendToSerial("\r");
        } else {
            sendToSerial(parameter + "\r");
        }
        break;

    case ScriptCommand::SendBreak:
        sendBreak();
        break;

    case ScriptCommand::Goto:
        if (parameter.startsWith("@")) {
            scriptParser->jumpToLabel(parameter);
            scriptTimer->start(); // Restart the timer to continue execution
        }
        break;

    default:
        appendToTerminal(
            QString("\n[SCRIPT] Unsupported body command: %1\n").arg(cmdName));
        break;
    }
}
void MainWindow::executeWatchdogCommands() {
    if (watchdogBodyCommands.isEmpty()) {
        return;
    }

    // Execute each command in the watchdog body
    for (const QString &cmd : watchdogBodyCommands) {
        executeBodyCommand(cmd);
    }
}
void MainWindow::handleWatchdogTimeout() {
    watchdogTimer->stop();
    watchdogActive = false;

    appendToTerminal(QString("\n[SCRIPT] Watchdog timed out after %1 seconds\n")
                         .arg(watchdogTimeout));

    // Continue with script execution
    if (scriptRunning) {
        scriptTimer->start();
    }
}

void MainWindow::onScriptPaused() {
    if (scriptRunning) {
        if (scriptTimer->isActive()) {
            scriptTimer->stop();
            appendToTerminal("\n[SCRIPT] Script execution PAUSED\n");
        } else {
            scriptTimer->start();
            appendToTerminal("\n[SCRIPT] Script execution RESUMED\n");
        }
    }
}

void MainWindow::onScriptStopped() {
    stopScript(); // Reuse your existing stop function
    appendToTerminal("\n[SCRIPT] Script execution STOPPED from command view\n");
}
