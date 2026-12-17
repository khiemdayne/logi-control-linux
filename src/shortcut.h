#pragma once
#include <QString>
#include <QVector>
namespace Shortcut {
bool parse(const QString &text,QVector<int> &keys,QString &error);
bool isModifier(int key);
QVector<int> supportedKeys();
QString name(int key);
}
