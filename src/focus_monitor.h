#pragma once
#include <QObject>
class FocusMonitor : public QObject {
    Q_OBJECT
    QString current;
    bool available=false;
    quint64 revision=0;
public:
    explicit FocusMonitor(QObject *parent=nullptr);
    QString appId()const{return current;}
    bool isAvailable()const{return available;}
private slots:
    void receiveApp(const QString &appId);
    void ownerChanged(const QString &service,const QString &oldOwner,const QString &newOwner);
    void query();
signals:
    void changed(const QString &appId);
    void availabilityChanged(bool available);
};
