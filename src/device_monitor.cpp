#include "device_monitor.h"
#include <QSocketNotifier>
#include <QDBusConnection>
#include <libudev.h>
namespace {
bool isLogitech(udev_device *device){
    for(auto *p=device;p;p=udev_device_get_parent(p)){
        const char *vendor=udev_device_get_sysattr_value(p,"idVendor");
        if(vendor && QByteArray(vendor).toLower()=="046d")return true;
        const char *hid=udev_device_get_property_value(p,"HID_ID");
        if(hid){const auto parts=QByteArray(hid).split(':');if(parts.size()==3 && parts[1].toUInt(nullptr,16)==0x046d)return true;}
    }
    return false;
}
}
DeviceMonitor::DeviceMonitor(bool enabled,QObject *parent):QObject(parent){
    if(!enabled)return;
    QDBusConnection::systemBus().connect("org.freedesktop.login1","/org/freedesktop/login1","org.freedesktop.login1.Manager","PrepareForSleep",this,SLOT(sleepChanged(bool)));
    context=udev_new();if(!context)return;
    monitor=udev_monitor_new_from_netlink(context,"udev");if(!monitor)return;
    if(udev_monitor_filter_add_match_subsystem_devtype(monitor,"hidraw",nullptr)<0 || udev_monitor_enable_receiving(monitor)<0)return;
    const int fd=udev_monitor_get_fd(monitor);if(fd<0)return;
    notifier=new QSocketNotifier(fd,QSocketNotifier::Read,this);connect(notifier,&QSocketNotifier::activated,this,[this]{drain();});
}
DeviceMonitor::~DeviceMonitor(){if(notifier){notifier->setEnabled(false);delete notifier;}if(monitor)udev_monitor_unref(monitor);if(context)udev_unref(context);}
void DeviceMonitor::drain(){
    while(auto *device=udev_monitor_receive_device(monitor)){
        const auto action=QString::fromUtf8(udev_device_get_action(device));const auto node=QString::fromUtf8(udev_device_get_devnode(device));
        if(action=="add" || action=="remove" || action=="change")emit topologyChanged(node,action,isLogitech(device));
        udev_device_unref(device);
    }
}
void DeviceMonitor::sleepChanged(bool sleeping){if(!sleeping)emit resumed();}
int DiscoveryBackoff::nextDelay(){
    static const int delays[]{1000,2000,4000,8000,16000,30000};
    if(!active || attempt>=6){active=false;return -1;}return delays[attempt++];
}
