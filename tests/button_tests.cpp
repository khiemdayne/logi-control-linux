#include "button_actions.h"
#include "hidpp.h"
#include <QCoreApplication>
#include <linux/input-event-codes.h>
#include <iostream>
#include <stdexcept>
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    try {
        Profile p;check(Buttons::mappings(p).isEmpty(),"native buttons unnecessarily diverted");
        check(!Buttons::mappings(p,true).contains(0xfd),"default DPI function was diverted by app profiles");
        p.top="Shortcut:Ctrl+C";check(Buttons::mappings(p).value(0xfd)==QVector<int>({KEY_LEFTCTRL,KEY_C}),"DPI switch shortcut missing");
        Hidpp::Device topDevice;topDevice.name="Lift";topDevice.controlsFeature=9;Hidpp::Control topControl;topControl.cid=0xfd;topControl.flags=0x130;topDevice.controls={topControl};
        Buttons::validatePlan(topDevice,Buttons::mappings(p));p.top="Native DPI";
        p.back="Volume up";p.forward="Volume up";p.middle="Disabled";
        const auto mapping=Buttons::mappings(p);check(mapping.size()==3 && mapping.value(0x53)==QVector<int>{KEY_VOLUMEUP} && mapping.value(0x52).isEmpty(),"action mapping");
        Hidpp::Device device;device.name="LIFT VERTICAL ERGONOMIC MOUSE";device.controlsFeature=9;
        for(int cid:{0x52,0x53,0x56}){Hidpp::Control c;c.cid=cid;c.flags=0x30;device.controls.append(c);}
        Buttons::validatePlan(device,mapping);
        for(int mode=0;mode<4;++mode){
            auto invalid=device;
            if(mode==0)invalid.name="Other mouse";
            if(mode==1)invalid.controls[0].flags=0x10;
            if(mode==2)invalid.controls[0].reporting=1;
            if(mode==3)invalid.controls[0].mappedTo=0x53;
            bool rejected=false;try{Buttons::validatePlan(invalid,mapping);}catch(const std::exception &){rejected=true;}check(rejected,"unsafe diversion plan accepted");
        }
        QVector<QPair<int,bool>> events;
        Buttons::Router router(mapping,[&](int key,bool down){events.append({key,down});});
        router.update({0x53});router.update({0x53});router.update({0x53,0x56});router.update({0x56});
        check(events==QVector<QPair<int,bool>>({{KEY_VOLUMEUP,true}}),"shared action released too early or repeated");
        router.update({0x52,0x9999});check(events.size()==2 && events.last()==qMakePair(int(KEY_VOLUMEUP),false),"disabled or unrelated input emitted");
        router.update({0x56});router.releaseAll();router.releaseAll();check(events.size()==4 && !events.last().second,"shutdown release");
        QByteArray report(20,'\0');report[0]=0x11;report[1]=2;report[2]=9;report[5]=0x53;
        QSet<int> pressed{999};check(Buttons::decode(report,2,9,pressed) && pressed==QSet<int>{0x53},"button snapshot decode");
        auto bad=report;bad[3]=1;check(!Buttons::decode(bad,2,9,pressed) && pressed==QSet<int>{0x53},"reply was treated as notification");
        bad=report;bad[1]=3;check(!Buttons::decode(bad,2,9,pressed),"wrong slot accepted");
        bad=report;bad[2]=10;check(!Buttons::decode(bad,2,9,pressed),"wrong feature accepted");
        bad=report;bad[7]=0x53;check(!Buttons::decode(bad,2,9,pressed),"duplicate CID accepted");
        bad=report;bad[9]=0x56;check(!Buttons::decode(bad,2,9,pressed),"gap in snapshot accepted");
        check(!Buttons::decode(report.left(12),2,9,pressed),"truncated event accepted");
        report[5]=0;check(Buttons::decode(report,2,9,pressed) && pressed.isEmpty(),"release snapshot rejected");
        std::atomic_bool stopping{false};int pingReads=0,stateReads=0;
        Hidpp::Exchange heartbeat=[&](quint8,quint8 feature,quint8 function,const QByteArray &payload){
            if(feature==0){check(function==1,"heartbeat ping function");if(++pingReads<3)throw Hidpp::TimeoutError("late ping");return QByteArray(2,'\0')+payload[2];}
            check(function==2,"heartbeat performed a write");if(++stateReads<3)throw Hidpp::TimeoutError("late state");return payload+QByteArray::fromHex("010000");
        };
        Buttons::Mapping heartbeatMapping;heartbeatMapping.insert(0xfd,{KEY_LEFTMETA,KEY_D});
        check(Hidpp::checkButtonSession(heartbeat,2,9,heartbeatMapping,0,stopping) && pingReads==3 && stateReads==3,"transient heartbeat timeout ended session");
        int attempts=0;bool failed=false;
        try{Hidpp::checkButtonSession([&](quint8,quint8,quint8,const QByteArray &)->QByteArray{++attempts;throw Hidpp::TimeoutError("offline");},2,9,heartbeatMapping,0,stopping);}catch(const Hidpp::TimeoutError &){failed=true;}
        check(failed && attempts==3,"heartbeat retries unbounded");
        attempts=0;failed=false;
        try{Hidpp::checkButtonSession([&](quint8,quint8,quint8,const QByteArray &)->QByteArray{++attempts;throw std::runtime_error("protocol error");},2,9,heartbeatMapping,0,stopping);}catch(const std::runtime_error &){failed=true;}
        check(failed && attempts==1,"permanent heartbeat error retried");
        stopping=true;check(!Hidpp::checkButtonSession(heartbeat,2,9,heartbeatMapping,0,stopping),"stop did not cancel heartbeat");
        bool diverted=false;int writes=0;
        Hidpp::Exchange exchange=[&](quint8 slot,quint8 feature,quint8 function,const QByteArray &payload){
            check(slot==2 && feature==9,"wrong diversion target");
            if(function==3){check(payload.size()==5 && payload.left(2)==QByteArray::fromHex("0053") && payload.mid(3)==QByteArray(2,'\0'),"mapping or persistent flags touched");check(payload[2]==2 || payload[2]==3,"invalid diversion flags");diverted=payload[2]==3;++writes;return payload;}
            check(function==2 && payload==QByteArray::fromHex("0053"),"read-back absent");
            return payload+QByteArray(1,char(diverted?1:0))+QByteArray(2,'\0');
        };
        Hidpp::setDiverted(exchange,2,9,0x53,true);check(diverted && writes==1,"enable diversion");
        Hidpp::setDiverted(exchange,2,9,0x53,false);check(!diverted && writes==2,"restore diversion");
        bool rejected=false;try{Hidpp::setDiverted([&](quint8 s,quint8 f,quint8 fn,const QByteArray &data){auto r=exchange(s,f,fn,data);if(fn==2)r[2]=0;return r;},2,9,0x53,true);}catch(const std::exception &){rejected=true;}check(rejected,"false diversion ACK accepted");
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
