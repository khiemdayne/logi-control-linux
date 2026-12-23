#include "app_profiles.h"
#include <QRegularExpression>
#include <QStandardPaths>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QSaveFile>
#include <QJsonDocument>
bool AppProfiles::validId(const QString &id){return id.size()<=200 && QRegularExpression("\\A[A-Za-z0-9_@+.-]+\\.desktop\\z").match(id).hasMatch();}
QString AppProfiles::defaultPath(const QString &model){return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)+(model=="mx-master-4"?"/mx-master-4-app-profiles.json":"/app-profiles.json");}
Profile AppProfiles::resolve(const QString &appId,const Profile &fallback)const{
    auto result=profiles.value(appId,fallback);if(result.model!=fallback.model)result=fallback;result.dpi=fallback.dpi;return result;
}
bool AppProfiles::save(const QString &path,QString &error)const{
    if(profiles.size()>100){error="Tối đa 100 profile ứng dụng";return false;}
    QJsonObject entries;
    for(auto it=profiles.cbegin();it!=profiles.cend();++it){if(!validId(it.key()) || !it.value().valid(error)){if(error.isEmpty())error="App ID không hợp lệ";return false;}entries.insert(it.key(),it.value().toJson());}
    if(!QDir().mkpath(QFileInfo(path).absolutePath())){error="Không tạo được thư mục profile";return false;}
    QSaveFile file(path);const auto bytes=QJsonDocument(QJsonObject{{"version",1},{"profiles",entries}}).toJson();
    if(!file.open(QIODevice::WriteOnly) || file.write(bytes)!=bytes.size() || !file.commit()){error=file.errorString();return false;}return true;
}
bool AppProfiles::load(const QString &path,QString &error){
    QFile file(path);if(!file.open(QIODevice::ReadOnly)){error=file.errorString();return false;}
    if(file.size()>1024*1024){error="Tệp profile quá lớn";return false;}
    QJsonParseError parse;const auto doc=QJsonDocument::fromJson(file.readAll(),&parse);const auto root=doc.object();
    if(parse.error!=QJsonParseError::NoError || !doc.isObject() || root.value("version").toDouble()!=1 || !root.value("profiles").isObject()){error="Tệp profile ứng dụng không hợp lệ";return false;}
    const auto entries=root.value("profiles").toObject();if(entries.size()>100){error="Quá nhiều profile";return false;}
    QMap<QString,Profile> next;
    for(auto it=entries.begin();it!=entries.end();++it){Profile p;if(!validId(it.key()) || !it.value().isObject() || !Profile::fromJson(it.value().toObject(),p,error)){if(error.isEmpty())error="Profile ứng dụng không hợp lệ";return false;}next.insert(it.key(),p);}
    profiles=next;return true;
}
