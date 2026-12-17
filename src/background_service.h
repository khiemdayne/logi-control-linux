#pragma once
#include "hidpp.h"
#include <QJsonObject>
namespace Background {
QString socketPath();
QJsonObject deviceJson(const Hidpp::Device &device);
Hidpp::Device deviceFromJson(const QJsonObject &json);
QJsonObject request(const QJsonObject &message,int timeout=1500);
bool ensureRunning(QString &error);
int run(bool restore,bool noHardware=false);
}
