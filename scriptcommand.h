#ifndef SCRIPTCOMMAND_H
#define SCRIPTCOMMAND_H

#pragma once

#include <QApplication>

class ScriptCommand {
public:
    enum Type {
        MsgBox,
        Pause,
        SendLine,
        SendBreak,
        WatchDog,
        If,
        Goto,
        Insert,
        Flush,
        Unknown
    };

    ScriptCommand();

    Type type;
    QString rawCommand;
    QString parameter;
    QStringList bodyCommands;
    int lineNumber;

    static Type commandTypeFromString(const QString &cmd);

    void clear();
};


#endif // SCRIPTCOMMAND_H
