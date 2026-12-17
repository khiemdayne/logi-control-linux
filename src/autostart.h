#pragma once
#include <QString>
namespace Autostart {
QString entryPath(const QString &configRoot);
QString desktopEntry(const QString &executable, bool enabled);
bool enabled(const QString &configRoot);
bool setEnabled(const QString &configRoot,const QString &executable,bool on,QString &error);
}
