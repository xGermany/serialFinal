#include "scriptvariable.h"


ScriptVariable::ScriptVariable()
    : type(String), intValue(0), floatValue(0.0), boolValue(false) {}

ScriptVariable ScriptVariable::fromString(const QString &value) {
    ScriptVariable var;
    var.rawValue = value;

    // Check if it's an array
    if (value.startsWith("[") && value.endsWith("]")) {
        var.type = ScriptVariable::Array;
        QString arrayContent = value.mid(1, value.length() - 2);
        QStringList items = arrayContent.split(",");
        for (QString &item : items) {
            item = item.trimmed();
            // Remove quotes if present
            if (item.startsWith("\"") && item.endsWith("\"")) {
                item = item.mid(1, item.length() - 2);
            }
        }
        var.arrayValue = items;
        return var;
    }

    // Check if it's a boolean
    if (value.toLower() == "true") {
        var.type = ScriptVariable::Boolean;
        var.boolValue = true;
        return var;
    }
    if (value.toLower() == "false") {
        var.type = ScriptVariable::Boolean;
        var.boolValue = false;
        return var;
    }

    // Check if it's a hex value
    if (value.startsWith("0x")) {
        bool ok;
        var.intValue = value.toInt(&ok, 16);
        if (ok) {
            var.type = ScriptVariable::Hex;
            return var;
        }
    }

    // Check if it's an integer
    bool isInt;
    int intVal = value.toInt(&isInt);
    if (isInt) {
        var.type = ScriptVariable::Integer;
        var.intValue = intVal;
        return var;
    }

    // Check if it's a float
    bool isFloat;
    double floatVal = value.toDouble(&isFloat);
    if (isFloat || value.contains(".")) {
        var.type = ScriptVariable::Float;
        var.floatValue = floatVal;
        var.stringValue = value; // keep original
        return var;
    }

    // Default to string
    // Remove quotes if present
    QString strValue = value;
    if (strValue.startsWith("\"") && strValue.endsWith("\"")) {
        strValue = strValue.mid(1, strValue.length() - 2);
    }
    var.type = ScriptVariable::String;
    var.stringValue = strValue;
    return var;
}

QString ScriptVariable::toString() const {
    switch (type) {
    case Integer:
        return QString::number(intValue);
    case String:
        return stringValue;
    case Array:
        return "[" + arrayValue.join(", ") + "]";
    case Float:
        return stringValue.isEmpty() ? QString::number(floatValue) : stringValue;
    case Hex:
        return "0x" + QString::number(intValue, 16);
    case Boolean:
        return boolValue ? "true" : "false";
    default:
        return stringValue;
    }
}

bool ScriptVariable::toBool() const {
    switch (type) {
    case Boolean:
        return boolValue;
    case Integer:
        return intValue != 0;
    case Float:
        return floatValue != 0.0;
    case String:
        return !stringValue.isEmpty() && stringValue.toLower() != "false";
    case Array:
        return !arrayValue.isEmpty();
    default:
        return false;
    }
}
