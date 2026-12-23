#include "profile.h"
#include "shortcut.h"
#include "ring_actions.h"
#include <QJsonArray>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
QStringList Profile::actions() { return {"Back", "Forward", "Middle click", "Play / Pause", "Volume up", "Volume down", "Disabled", "Keyboard shortcut", "Native DPI"}; }
QString Profile::defaultPath(const QString &model) { return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + (model=="mx-master-4"?"/mx-master-4.json":"/lift.json"); }
Profile Profile::forModel(const QString &model){Profile p;p.model=model;return p;}
bool Profile::valid(QString &error) const {
    if(model!="lift" && model!="mx-master-4"){error="Mẫu chuột không được hỗ trợ";return false;}
    const int low=model=="lift"?400:200, high=model=="lift"?4000:8000;
    if(dpi<low || dpi>high){error=QString("DPI phải nằm trong khoảng %1–%2").arg(low).arg(high);return false;}
    if(model=="mx-master-4" && top!="Native DPI"){error="MX Master 4 không có nút DPI của Lift";return false;}
    for(auto it=extraButtons.cbegin();it!=extraButtons.cend();++it){
        if(model!="mx-master-4" || (it.key()!=0xc3 && it.key()!=0xc4 && it.key()!=0x1a0)){error="Nút bổ sung không hợp lệ";return false;}
        if(it.value()=="Native")continue;
        if(it.value()=="Actions Ring" && it.key()==0x1a0)continue;
        if(it.value().startsWith("Shortcut:")){QVector<int> keys;if(!Shortcut::parse(it.value().mid(9),keys,error))return false;}
        else if(!actions().contains(it.value()) || it.value()=="Native DPI" || it.value()=="Keyboard shortcut"){error="Chức năng nút bổ sung không hợp lệ";return false;}
    }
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
    if(gestureButton!=0x52 && gestureButton!=0x53 && gestureButton!=0x56 && !(model=="lift" && gestureButton==0xfd) && !(model=="mx-master-4" && (gestureButton==0xc3 || gestureButton==0xc4 || gestureButton==0x1a0))){error="Nút gesture không hợp lệ";return false;}
    if(!Ring::valid(ringActions,error))return false;
    if(gestures && gestureButton==0x1a0 && extraButtons.value(0x1a0)=="Actions Ring"){error="Chọn nút gesture khác khi Haptic đang mở Actions Ring";return false;}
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
    if ((o.value("version").toDouble() != 1 && o.value("version").toDouble() != 2 && o.value("version").toDouble() != 3 && o.value("version").toDouble() != 4 && o.value("version").toDouble() != 5 && o.value("version").toDouble() != 6) || dpi < 200 || dpi > 8000 || int(dpi) != dpi) { error = "Unsupported version or DPI"; return false; }
    Profile next;
    if(o.value("version").toInt()>=5){
        if(!o.value("model").isString() || !o.value("extraButtons").isObject()){error="Thiếu mẫu chuột hoặc nút bổ sung";return false;}
        next.model=o.value("model").toString();const auto extras=o.value("extraButtons").toObject();
        for(auto it=extras.begin();it!=extras.end();++it){bool ok=false;const int cid=it.key().toInt(&ok);if(!ok || QString::number(cid)!=it.key() || !it.value().isString()){error="Nút bổ sung không hợp lệ";return false;}next.extraButtons.insert(cid,it.value().toString());}
    }
    if(o.value("version").toInt()>=6){if(!o.value("ring").isArray()){error="Thiếu cấu hình Actions Ring";return false;}next.ringActions.clear();for(auto value:o.value("ring").toArray()){if(!value.isString()){error="Ô Actions Ring không hợp lệ";return false;}next.ringActions.append(value.toString());}}
    next.dpi = int(dpi); next.back = o.value("back").toString(); next.forward = o.value("forward").toString(); next.middle = o.value("middle").toString();
    if(o.value("version").toDouble()>=3){
        if(!o.value("gesture").isObject()){error="Thiếu cấu hình gesture";return false;}
        const auto g=o.value("gesture").toObject();
        const double button=g.value("button").toDouble(-1), threshold=g.value("threshold").toDouble(-1);
        if(!g.value("enabled").isBool() || button<0 || button>65535 || int(button)!=button || threshold<40 || threshold>2000 || int(threshold)!=threshold){error="Cấu hình gesture không hợp lệ";return false;}
        next.gestures=g.value("enabled").toBool();next.gestureButton=int(button);next.gestureThreshold=int(threshold);
        next.gestureUp=g.value("up").toString();next.gestureDown=g.value("down").toString();next.gestureLeft=g.value("left").toString();next.gestureRight=g.value("right").toString();
    }
    if(o.value("version").toDouble()>=4)next.top=o.value("top").toString();
    if(!next.valid(error))return false;
    profile = next;
    return true;
}

QJsonObject Profile::toJson()const{
    const QJsonObject gesture{{"enabled",gestures},{"button",gestureButton},{"threshold",gestureThreshold},{"up",gestureUp},{"down",gestureDown},{"left",gestureLeft},{"right",gestureRight}};
    QJsonObject extras;for(auto it=extraButtons.cbegin();it!=extraButtons.cend();++it)extras.insert(QString::number(it.key()),it.value());
    QJsonArray ring;for(const auto &a:ringActions)ring.append(a);
    return QJsonObject{{"ring",ring},{"model",model},{"extraButtons",extras},{"version",6},{"dpi",dpi},{"back",back},{"forward",forward},{"middle",middle},{"top",top},{"gesture",gesture}};
}
