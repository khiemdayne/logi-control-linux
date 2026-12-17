#include "profile.h"
#include "shortcut.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
QStringList Profile::actions() { return {"Back", "Forward", "Middle click", "Play / Pause", "Volume up", "Volume down", "Disabled", "Keyboard shortcut", "Native DPI"}; }
QString Profile::defaultPath() { return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/lift.json"; }
bool Profile::valid(QString &error) const {
    if(dpi<400 || dpi>4000){error="DPI phải nằm trong khoảng 400–4000";return false;}
    for(const auto &action:{back,forward,middle}){
        if(action.startsWith("Shortcut:")){
            QVector<int> keys;if(!Shortcut::parse(action.mid(9),keys,error))return false;
        }else if(!actions().contains(action) || action=="Keyboard shortcut" || action=="Native DPI"){
            error="Chức năng nút không hợp lệ";return false;
        }
    }
    if(top!="Native DPI"){
        if(top.startsWith("Shortcut:")){QVector<int> keys;if(!Shortcut::parse(top.mid(9),keys,error))return false;}
        else if(!actions().contains(top) || top=="Keyboard shortcut"){error="Chức năng nút DPI không hợp lệ";return false;}
    }
    if(gestureButton!=0xfd && gestureButton!=0x52 && gestureButton!=0x53 && gestureButton!=0x56){error="Nút gesture không hợp lệ";return false;}
    if(gestureThreshold<40 || gestureThreshold>2000){error="Ngưỡng gesture phải nằm trong khoảng 40–2000";return false;}
    if(gestures)for(const auto &text:{gestureUp,gestureDown,gestureLeft,gestureRight}){QVector<int> keys;if(!Shortcut::parse(text,keys,error))return false;}
    return true;
}
bool Profile::save(const QString &path, QString &error) const {
    if(!valid(error))return false;
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) { error = "Cannot create configuration directory"; return false; }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) { error = file.errorString(); return false; }
    const auto bytes=QJsonDocument(toJson()).toJson();
    if (file.write(bytes) != bytes.size() || !file.commit()) { error = file.errorString(); return false; }
    return true;
}
bool Profile::load(const QString &path, Profile &profile, QString &error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { error = file.errorString(); return false; }
    QJsonParseError parse;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject()) { error = "Malformed configuration"; return false; }
    return fromJson(doc.object(),profile,error);
}
bool Profile::fromJson(const QJsonObject &o,Profile &profile,QString &error){
    const double dpi = o.value("dpi").toDouble(-1);
    if ((o.value("version").toDouble() != 1 && o.value("version").toDouble() != 2 && o.value("version").toDouble() != 3 && o.value("version").toDouble() != 4) || dpi < 400 || dpi > 4000 || int(dpi) != dpi) { error = "Unsupported version or DPI"; return false; }
    Profile next;
    next.dpi = int(dpi); next.back = o.value("back").toString(); next.forward = o.value("forward").toString(); next.middle = o.value("middle").toString();
    if(o.value("version").toDouble()>=3){
        if(!o.value("gesture").isObject()){error="Thiếu cấu hình gesture";return false;}
        const auto g=o.value("gesture").toObject();
        const double button=g.value("button").toDouble(-1), threshold=g.value("threshold").toDouble(-1);
        if(!g.value("enabled").isBool() || button<0 || button>65535 || int(button)!=button || threshold<40 || threshold>2000 || int(threshold)!=threshold){error="Cấu hình gesture không hợp lệ";return false;}
        next.gestures=g.value("enabled").toBool();next.gestureButton=int(button);next.gestureThreshold=int(threshold);
        next.gestureUp=g.value("up").toString();next.gestureDown=g.value("down").toString();next.gestureLeft=g.value("left").toString();next.gestureRight=g.value("right").toString();
    }
    if(o.value("version").toDouble()==4)next.top=o.value("top").toString();
    if(!next.valid(error))return false;
    profile = next;
    return true;
}

QJsonObject Profile::toJson()const{
    const QJsonObject gesture{{"enabled",gestures},{"button",gestureButton},{"threshold",gestureThreshold},{"up",gestureUp},{"down",gestureDown},{"left",gestureLeft},{"right",gestureRight}};
    return QJsonObject{{"version",4},{"dpi",dpi},{"back",back},{"forward",forward},{"middle",middle},{"top",top},{"gesture",gesture}};
}
