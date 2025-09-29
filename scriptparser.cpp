#include "scriptparser.h"
#include "scriptvariable.h"

ScriptParser::ScriptParser(QObject *parent)
    : QObject(parent), currentCommandIndex(0) {}

bool ScriptParser::parseScript(const QString &scriptContent) {
    // Clear previous data
    variables.clear();
    commands.clear();
    labels.clear();
    currentCommandIndex = 0;

    QStringList lines = scriptContent.split('\n', Qt::SkipEmptyParts);
    QString currentSection;
    QStringList currentCommandBody;
    QString currentCommandType;
    bool inCommandBlock = false;
    int lineNumber = 0;

    for (const QString &line : lines) {
        lineNumber++;
        QString trimmedLine = line.trimmed();

        // Skip empty lines and comments
        if (trimmedLine.isEmpty() || trimmedLine.startsWith("//")) {
            continue;
        }

        // Remove inline comments
        int commentPos = trimmedLine.indexOf("//");
        if (commentPos >= 0) {
            trimmedLine = trimmedLine.left(commentPos).trimmed();
        }

        // Section detection
        if (trimmedLine == "varSec {") {
            currentSection = "varSec";
            continue;
        }
        if (trimmedLine == "main {") {
            currentSection = "main";
            continue;
        }

        // Handle section endings
        if (trimmedLine == "}") {
            if (currentSection == "varSec") {
                currentSection.clear();
            }

            if (inCommandBlock) {
                currentCommandType.clear();
                currentCommandBody.clear();
                inCommandBlock = false;
            } else {
                currentSection.clear();
            }
            continue;
        }

        // Process variables in varSec
        if (currentSection == "varSec") {
            int equalPos = trimmedLine.indexOf("=");
            if (equalPos > 0) {
                QString varName = trimmedLine.left(equalPos).trimmed();
                QString varValue = trimmedLine.mid(equalPos + 1).trimmed();

                // Remove trailing semicolon
                if (varValue.endsWith(";")) {
                    varValue.chop(1);
                    varValue = varValue.trimmed();
                }

                variables[varName] = ScriptVariable::fromString(varValue);
            }
            continue;
        }

        // Process commands in main section
        if (currentSection == "main") {
            // If we're inside a command block, add to body
            if (inCommandBlock) {

                for (int i = commands.count() - 1; i >= 0; --i) {

                    if (commands[i].type == ScriptCommand::WatchDog) {
                        commands[i].bodyCommands.append(trimmedLine);
                        break;
                    }
                    if (commands[i].type == ScriptCommand::If) {
                        commands[i].bodyCommands.append(trimmedLine);
                        break;
                    }
                }
                continue;
            }


            if (trimmedLine.startsWith("watchdog", Qt::CaseInsensitive) ||
                trimmedLine.startsWith("if")) {
                QStringList parts = trimmedLine.split(' ', Qt::SkipEmptyParts);
                if (parts.size() >= 1) {
                    currentCommandType = parts[0];


                    QString parameter = trimmedLine.mid(parts[0].length()).trimmed();


                    if (parameter.startsWith("(") && parameter.endsWith(")")) {
                        parameter = parameter.mid(1, parameter.length() - 2).trimmed();
                    }

                    if (parameter.endsWith("{")) {
                        parameter = parameter.left(parameter.length() - 1).trimmed();
                    }

                    // Create the command
                    ScriptCommand cmd;
                    cmd.lineNumber = lineNumber;
                    cmd.rawCommand = currentCommandType;
                    cmd.type = ScriptCommand::commandTypeFromString(currentCommandType);
                    cmd.parameter = parameter;

                    commands.append(cmd);
                    inCommandBlock = true;
                    currentCommandBody.clear();
                }
                continue;
            }

            ScriptCommand cmd;
            cmd.lineNumber = lineNumber;

            QStringList parts = trimmedLine.split(' ', Qt::SkipEmptyParts);
            if (parts.size() >= 1) {
                cmd.type = ScriptCommand::commandTypeFromString(parts[0]);
                cmd.rawCommand = parts[0];
                // Check for labels
                if (trimmedLine.startsWith("@")) {
                    QString label = trimmedLine;
                    labels[label] = commands.size();
                    continue;
                }

                if (parts.size() > 1) {
                    cmd.parameter = parts.mid(1).join(" ");
                }

                commands.append(cmd);
            }
        }
    }
    return true;
}

void ScriptParser::processVariableLine(const QString &line) {
    // Handle different variable assignment formats
    QString processedLine = line;

    if (processedLine.endsWith(';')) {
        processedLine.chop(1);
        processedLine = processedLine.trimmed();
    }

    int equalPos = processedLine.indexOf('=');
    if (equalPos > 0) {
        QString varName = processedLine.left(equalPos).trimmed();
        QString varValue = processedLine.mid(equalPos + 1).trimmed();

        variables[varName] = ScriptVariable::fromString(varValue);
    }
}

QString ScriptParser::resolveVariables(const QString &text) {
    QString result = text;
    QRegularExpression varRegex("\\$(\\w+)");
    QRegularExpressionMatchIterator i = varRegex.globalMatch(result);

    while (i.hasNext()) {
        QRegularExpressionMatch match = i.next();
        QString varName = match.captured(1);

        if (variables.contains(varName)) {
            result.replace("$" + varName, variables[varName].toString());
        }
    }

    return result;
}

ScriptCommand ScriptParser::getNextCommand() {
    if (currentCommandIndex < commands.size()) {
        return commands[currentCommandIndex++];
    }
    return ScriptCommand();
}

void ScriptParser::jumpToLabel(const QString &label) {
    if (labels.contains(label)) {
        currentCommandIndex = labels[label];
    } else {
    }
}
