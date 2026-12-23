#include "ring_actions.h"
#include "ring_widget.h"
#include "profile.h"
#include "button_actions.h"
#include <QApplication>
#include <QToolButton>
#include <QKeyEvent>
#include <QJsonArray>
#include <QDir>
#include <linux/input-event-codes.h>
#include <stdexcept>
#include <iostream>
static void check(bool value,const char *message){if(!value)throw std::runtime_error(message);}
int main(int argc,char **argv){qputenv("QT_QPA_PLATFORM","offscreen");QApplication app(argc,argv);try{
    Ring::PendingActions queue;check(!queue.enqueue({KEY_C}),"inactive session accepted ring action");queue.begin();check(queue.enqueue({KEY_LEFTMETA}),"active session rejected ring action");queue.end();check(queue.take().isEmpty() && !queue.enqueue({KEY_C}),"stopped session retained stale action");queue.begin();check(queue.take().isEmpty(),"reconnected session replayed old action");for(int i=0;i<16;++i)check(queue.enqueue({KEY_C}),"bounded queue rejected allowed action");check(!queue.enqueue({KEY_C}) && queue.take().size()==16,"ring action queue unbounded");
    Ring::Trigger trigger;check(!trigger.update(false) && !trigger.update(true) && !trigger.update(true) && trigger.update(false) && !trigger.update(false),"ring opened before release or repeated");
    auto p=Profile::forModel("mx-master-4");p.extraButtons[0x1a0]="Actions Ring";QString error;check(p.valid(error),"Haptic ring rejected");check(Buttons::mappings(p).contains(0x1a0) && Buttons::mappings(p).value(0x1a0).isEmpty(),"ring trigger emits native key");
    p.gestures=true;p.gestureButton=0x1a0;check(!p.valid(error),"ring conflicts with gesture");p.gestures=false;
    p.ringActions[2]="Shortcut:Win";Profile restored;check(Profile::fromJson(p.toJson(),restored,error) && restored.ringActions==p.ringActions && restored.extraButtons==p.extraButtons,"ring config round trip");
    auto old=p.toJson();old["version"]=5;old.remove("ring");check(Profile::fromJson(old,restored,error) && restored.ringActions==Ring::defaults(),"old profile ring migration");
    auto invalid=p.ringActions;invalid.removeLast();check(!Ring::valid(invalid,error),"invalid ring size accepted");invalid=Ring::defaults();invalid[0]="exec:bad";check(!Ring::valid(invalid,error),"arbitrary ring command accepted");
    check(Ring::keys("Screenshot")==QVector<int>{KEY_SYSRQ} && Ring::keys("Shortcut:Win")==QVector<int>{KEY_LEFTMETA} && Ring::keys("Play / Pause")==QVector<int>{KEY_PLAYPAUSE},"ring action keys wrong");
    QVector<QPair<int,bool>> events;Buttons::Router router(Buttons::mappings(p),[&](int code,bool down){events.append({code,down});});router.pulse(Ring::keys("Copy"));check(events==QVector<QPair<int,bool>>{{KEY_LEFTCTRL,true},{KEY_C,true},{KEY_C,false},{KEY_LEFTCTRL,false}},"ring shortcut pulse leaves held keys");
    int picked=-2,count=0;RingWidget ring(Ring::defaults());ring.selected=[&](int index){picked=index;++count;};ring.open();app.processEvents();
    const auto preview=qEnvironmentVariable("LOGI_UI_PREVIEW_DIR");if(!preview.isEmpty()){QDir().mkpath(preview);check(ring.grab().save(preview+"/actions-ring.png"),"ring preview failed");}
    auto *copy=ring.findChild<QToolButton *>("ringSlot_3");check(copy && copy->accessibleName()=="Sao chép","ring accessibility missing");copy->click();check(picked==3 && count==1 && !ring.isVisible(),"ring click did not select and hide");copy->click();check(count==1,"ring selection replayed");
    ring.open();app.processEvents();QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(&ring,&escape);check(picked==-1 && count==2,"Esc did not cancel");
    return 0;
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}}
