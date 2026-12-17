#include "autostart.h"
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <stdexcept>
namespace Autostart {
QString entryPath(const QString &configRoot){return QDir(configRoot).filePath("autostart/lift-control.desktop");}
QString desktopEntry(const QString &executable,bool enabled){
    if(!QDir::isAbsolutePath(executable) || executable.contains('\n') || executable.contains('\r') || executable.contains('\t') || executable.contains(QChar(0)))throw std::runtime_error("Invalid executable path");
    QString quoted;
    for(QChar c:executable){
        if(c=='%'){quoted+="%%";continue;}
        if(c=='\\' || c=='"' || c=='$' || c=='`')quoted+='\\';
        quoted+=c;
    }
    // Desktop string escaping is decoded before the Exec argument quoting.
    quoted.replace("\\","\\\\");
    return QString("[Desktop Entry]\nType=Application\nName=Lift Control\nExec=\"%1\" --daemon --restore\nIcon=input-mouse\nTerminal=false\nHidden=%2\n").arg(quoted,enabled?"false":"true");
}
bool enabled(const QString &configRoot){QFile f(entryPath(configRoot));return f.open(QIODevice::ReadOnly) && f.readAll().contains("\nHidden=false\n");}
bool setEnabled(const QString &configRoot,const QString &executable,bool on,QString &error){
    QByteArray bytes;
    try{bytes=desktopEntry(executable,on).toUtf8();}catch(const std::exception &e){error=QString::fromUtf8(e.what());return false;}
    if(!QDir().mkpath(QDir(configRoot).filePath("autostart"))){error="Cannot create autostart directory";return false;}
    QSaveFile f(entryPath(configRoot));
    if(!f.open(QIODevice::WriteOnly) || f.write(bytes)!=bytes.size() || !f.commit()){error=f.errorString();return false;}
    return true;
}
}
