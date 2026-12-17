#include "focus_monitor.h"
#include "app_profiles.h"
#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QTimer>
namespace {const QString service="org.liftcontrol.Focus";const QString path="/org/liftcontrol/Focus";}
FocusMonitor::FocusMonitor(QObject *parent):QObject(parent){
    auto bus=QDBusConnection::sessionBus();
    bus.connect(service,path,service,"ActiveAppChanged",this,SLOT(receiveApp(QString)));
    auto *watch=new QDBusServiceWatcher(service,bus,QDBusServiceWatcher::WatchForOwnerChange,this);
    connect(watch,&QDBusServiceWatcher::serviceOwnerChanged,this,&FocusMonitor::ownerChanged);
    QTimer::singleShot(0,this,&FocusMonitor::query);
}
void FocusMonitor::receiveApp(const QString &id){
    if(!id.isEmpty() && !AppProfiles::validId(id))return;
    ++revision;
    if(!available){available=true;emit availabilityChanged(true);}
    if(current!=id){current=id;emit changed(id);}
}
void FocusMonitor::ownerChanged(const QString &,const QString &,const QString &owner){
    ++revision;available=false;current.clear();emit availabilityChanged(false);emit changed({});if(!owner.isEmpty())query();
}
void FocusMonitor::query(){
    const auto expectedRevision=revision;
    auto message=QDBusMessage::createMethodCall(service,path,service,"GetActiveApp");
    auto *watch=new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message,1500),this);
    connect(watch,&QDBusPendingCallWatcher::finished,this,[this,watch,expectedRevision]{QDBusPendingReply<QString> reply=*watch;if(expectedRevision==revision && !reply.isError())receiveApp(reply.value());watch->deleteLater();});
}
