#include "scriptcommand.h"

ScriptCommand::ScriptCommand() : type(Unknown), lineNumber(0) {}

ScriptCommand::Type ScriptCommand::commandTypeFromString(const QString &cmd) {
    QString cmdLower = cmd.toLower();
    if (cmdLower == "msgbox")
        return ScriptCommand::MsgBox;
    if (cmdLower == "pause")
        return ScriptCommand::Pause;
    if (cmdLower == "sndl")
        return ScriptCommand::SendLine;
    if (cmdLower == "sndbreak")
        return ScriptCommand::SendBreak;
    if (cmdLower == "watchdog")
        return ScriptCommand::WatchDog;
    if (cmdLower == "if")
        return ScriptCommand::If;
    if (cmdLower == "goto")
        return ScriptCommand::Goto;
    if (cmdLower == "insert")
        return ScriptCommand::Insert;
    if (cmdLower == "flush")
        return ScriptCommand::Flush;
    return ScriptCommand::Unknown;
}

void ScriptCommand::clear() {
    type = Unknown;
    rawCommand.clear();
    parameter.clear();
    bodyCommands.clear();
    lineNumber = 0;
}
