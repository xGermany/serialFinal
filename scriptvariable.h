#ifndef SCRIPTVARIABLE_H
#define SCRIPTVARIABLE_H

#pragma once

#include <QApplication>
class ScriptVariable {
public:
    enum Type { Integer, String, Array, Float, Hex, Boolean };

    ScriptVariable();
    static ScriptVariable fromString(const QString &value);
    Type type;
    QString stringValue;
    int intValue;
    double floatValue;
    bool boolValue;
    QStringList arrayValue;
    QString rawValue;
    QString toString() const;

    bool toBool() const;
};


#endif // SCRIPTVARIABLE_H
