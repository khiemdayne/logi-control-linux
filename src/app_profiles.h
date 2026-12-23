#pragma once
#include "profile.h"
#include <QMap>
struct AppProfiles {
    QMap<QString,Profile> profiles;
    static bool validId(const QString &id);
    static QString defaultPath(const QString &model="lift");
    bool load(const QString &path,QString &error);
    bool save(const QString &path,QString &error) const;
    Profile resolve(const QString &appId,const Profile &fallback) const;
};
