#ifndef SCRIPTPARSER_H
#define SCRIPTPARSER_H
#include "scriptcommand.h"
#pragma once
#include <QApplication>
#include <QRegularExpression>
#include <QMap>

#include "scriptvariable.h"
#include "scriptcommand.h"

class ScriptParser : public QObject {
    Q_OBJECT

public:
    ScriptParser(QObject *parent = nullptr);

    bool parseScript(const QString &scriptContent);

    void processVariableLine(const QString &line);

    QString resolveVariables(const QString &text);

    bool hasNextCommand() const { return currentCommandIndex < commands.size(); }

    ScriptCommand getNextCommand();

    void jumpToLabel(const QString &label);

    QMap<QString, ScriptVariable> variables;
    QList<ScriptCommand> commands;
    QMap<QString, int> labels;
    int currentCommandIndex;
    QString lastError;
};


#endif // SCRIPTPARSER_H
