#include "gestures.h"
#include "button_actions.h"
#include "hidpp.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <linux/input-event-codes.h>
#include <iostream>
#include <stdexcept>
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    try {
        Profile p;p.gestures=true;p.gestureThreshold=100;p.gestureUp="Ctrl+C";p.gestureDown="Ctrl+V";p.gestureLeft="Alt+Left";p.gestureRight="Alt+Right";
        Gestures::Recognizer g(p,{BTN_SIDE});
        check(!g.button(false).triggered,"release without press fired");
        g.motion(500,0);g.button(true);g.motion(20,10);auto a=g.button(false);check(a.triggered && a.keys==QVector<int>{BTN_SIDE},"tap fallback lost");
        g.button(true);g.motion(0,-100);a=g.button(false);check(a.triggered && a.keys==QVector<int>({KEY_LEFTCTRL,KEY_C}),"up gesture");
        g.button(true);g.motion(0,100);a=g.button(false);check(a.triggered && a.keys==QVector<int>({KEY_LEFTCTRL,KEY_V}),"down gesture");
        g.button(true);g.motion(-110,0);a=g.button(false);check(a.keys==QVector<int>({KEY_LEFTALT,KEY_LEFT}),"left gesture");
        g.button(true);g.motion(110,0);g.motion(-1000,0);a=g.button(false);check(a.keys==QVector<int>({KEY_LEFTALT,KEY_RIGHT}),"direction changed after recognition");
        g.button(true);g.motion(100,100);check(!g.button(false).triggered,"ambiguous diagonal fired tap or gesture");
        g.button(true);g.motion(100,100);g.motion(100,0);check(g.button(false).keys==QVector<int>({KEY_LEFTALT,KEY_RIGHT}),"dominant-axis continuation");
        g.button(true);g.motion(0,-1000);g.cancel();check(!g.button(false).triggered,"cancel fired gesture");
        QByteArray report(20,'\0');report[0]=0x11;report[1]=2;report[2]=9;report[3]=0x10;report[4]=char(0xff);report[5]=char(0x9c);report[6]=0x01;report[7]=0x2c;int dx=0,dy=0;
        check(Gestures::decodeMotion(report,2,9,dx,dy) && dx==-100 && dy==300,"signed motion decode");
        check(!Gestures::decodeMotion(report,3,9,dx,dy) && !Gestures::decodeMotion(report.left(8),2,9,dx,dy),"unrelated or truncated motion accepted");
        const auto mapping=Buttons::mappings(p);check(mapping.contains(0x53) && mapping.value(0x53)==QVector<int>{BTN_SIDE},"native gesture button not diverted");
        QVector<QPair<int,bool>> events;Buttons::Router router(mapping,[&](int key,bool down){events.append({key,down});});
        router.pulse({KEY_LEFTCTRL,KEY_C});check(events==QVector<QPair<int,bool>>({{KEY_LEFTCTRL,true},{KEY_C,true},{KEY_C,false},{KEY_LEFTCTRL,false}}),"gesture action pulse order");
        Hidpp::Device d;d.name="Lift";d.controlsFeature=9;Hidpp::Control c;c.cid=0x53;c.flags=0x30;d.controls={c};bool rejected=false;
        try{Buttons::validatePlan(d,mapping,p.gestureButton);}catch(const std::exception &){rejected=true;}check(rejected,"raw-XY capability not enforced");d.controls[0].flags|=0x100;Buttons::validatePlan(d,mapping,p.gestureButton);
        bool enabled=false;int writes=0;
        Hidpp::Exchange exchange=[&](quint8,quint8,quint8 fn,const QByteArray &payload){
            if(fn==3){check(quint8(payload[2])==(writes==0?0x33:0x22),"raw-XY flags incorrect");enabled=writes==0;++writes;return payload;}
            return payload+QByteArray(1,char(enabled?0x11:0))+QByteArray(2,'\0');
        };
        Hidpp::setDiverted(exchange,2,9,0x53,true,true);Hidpp::setDiverted(exchange,2,9,0x53,false,true);check(writes==2,"gesture restore absent");
        QTemporaryDir temp;QString error;const auto path=temp.path()+"/gesture.json";
        check(p.save(path,error),"gesture save");Profile loaded;check(Profile::load(path,loaded,error) && loaded.gestures && loaded.gestureThreshold==100 && loaded.gestureUp==p.gestureUp,"gesture roundtrip");
        QFile fixture(path);check(fixture.open(QIODevice::WriteOnly),"version 2 fixture open");fixture.write("{\"version\":2,\"dpi\":1000,\"back\":\"Shortcut:Ctrl+C\",\"forward\":\"Forward\",\"middle\":\"Middle click\"}");fixture.close();
        check(Profile::load(path,loaded,error) && !loaded.gestures && loaded.back=="Shortcut:Ctrl+C","version 2 migration lost shortcut or enabled gestures");
        loaded.gestureThreshold=0;check(!loaded.save(path,error),"invalid threshold saved");
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
