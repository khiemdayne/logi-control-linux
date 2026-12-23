#pragma once
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QMap>
struct Profile {
    QString model="lift";
    QMap<int,QString> extraButtons;
    QStringList ringActions={"Files","Overview","Show desktop","Copy","Paste","Screenshot","Play / Pause","Undo"};
    static Profile forModel(const QString &model);
    int dpi = 1000;
    QString back = "Back", forward = "Forward", middle = "Middle click", top = "Native DPI";
    bool gestures=false;
    int gestureButton=0x53, gestureThreshold=120;
    QString gestureUp="Meta+Up", gestureDown="Meta+Down", gestureLeft="Alt+Left", gestureRight="Alt+Right";
    static QStringList actions();
    static QString defaultPath(const QString &model="lift");
    bool valid(QString &error) const;
    QJsonObject toJson() const;
    static bool fromJson(const QJsonObject &object,Profile &profile,QString &error);
    bool save(const QString &path, QString &error) const;
    static bool load(const QString &path, Profile &profile, QString &error);
};
