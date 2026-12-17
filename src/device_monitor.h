#pragma once
#include <QObject>
struct udev;
struct udev_monitor;
class QSocketNotifier;
class DeviceMonitor : public QObject {
    Q_OBJECT
    udev *context=nullptr;
    udev_monitor *monitor=nullptr;
    QSocketNotifier *notifier=nullptr;
    void drain();
private slots:
    void sleepChanged(bool sleeping);
public:
    explicit DeviceMonitor(bool enabled=true,QObject *parent=nullptr);
    ~DeviceMonitor() override;
    bool isAvailable()const{return notifier!=nullptr;}
signals:
    void topologyChanged(const QString &node,const QString &action,bool logitech);
    void resumed();
};
// Bounded retries only after startup/add/resume, never periodic scanning when connected.
class DiscoveryBackoff {
    int attempt=0;
    bool active=false;
public:
    void begin(){attempt=0;active=true;}
    void connected(){active=false;attempt=0;}
    int nextDelay();
};
