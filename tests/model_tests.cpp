#include "hidpp.h"
#include "profile.h"
#include "app_profiles.h"
#include "button_actions.h"
#include "recovery.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonDocument>
#include <linux/input-event-codes.h>
#include <stdexcept>
#include <iostream>
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);QTemporaryDir temp;qputenv("XDG_CONFIG_HOME",temp.path().toUtf8());
    try{
        Hidpp::Device mx;mx.name="MX Master 4";mx.unitId="mx-unit";mx.controlsFeature=13;
        for(int cid:{0x52,0x53,0x56,0xc3,0xc4,0x1a0}){Hidpp::Control c;c.cid=cid;c.flags=0x531;mx.controls.append(c);}
        check(mx.isSupported() && !mx.isLift() && mx.model()=="mx-master-4","MX identification");
        auto unsupported=mx;unsupported.name="MX Master 3S";check(!unsupported.isSupported(),"unsupported model accepted");
        auto lift=mx;lift.name="Lift";lift.unitId="lift-unit";check(lift.isSupported() && lift.model()=="lift","Lift identification regressed");
        Profile p=Profile::forModel("mx-master-4");QString error;
        check(p.valid(error) && Buttons::mappings(p).isEmpty() && !Buttons::mappings(p,true).contains(0xfd),"MX defaults divert buttons");
        for(int dpi:{200,250,8000}){p.dpi=dpi;check(p.valid(error),"MX DPI rejected");}
        p.dpi=8001;check(!p.valid(error),"MX invalid DPI accepted");p.dpi=1000;
        p.extraButtons={{0xc3,"Shortcut:Win"},{0xc4,"Volume up"},{0x1a0,"Disabled"}};
        const auto map=Buttons::mappings(p);check(map.size()==3 && map.value(0xc3)==QVector<int>{KEY_LEFTMETA} && !map.contains(0xfd),"MX extra mapping");
        Buttons::validatePlan(mx,map);
        auto missing=mx;missing.controls.removeLast();bool rejected=false;try{Buttons::validatePlan(missing,map);}catch(...){rejected=true;}check(rejected,"missing MX control accepted");
        p.gestures=true;p.gestureButton=0x1a0;check(p.valid(error),"MX gesture button rejected");Buttons::validatePlan(mx,map,p.gestureButton);
        Profile restored;check(Profile::fromJson(p.toJson(),restored,error) && restored.model==p.model && restored.extraButtons==p.extraButtons && restored.gestureButton==0x1a0,"MX JSON round trip");
        auto invalid=p;invalid.model="lift";check(!invalid.valid(error),"MX extras accepted in Lift profile");
        invalid=p;invalid.top="Shortcut:Win";check(!invalid.valid(error),"Lift DPI control accepted for MX");
        auto old=Profile{}.toJson();old["version"]=4;old.remove("model");old.remove("extraButtons");check(Profile::fromJson(old,restored,error) && restored.model=="lift","v4 Lift migration");
        Profile original;original.top="Shortcut:Meta+D";check(original.save(Profile::defaultPath(),error),"Lift fixture save");
        check(p.save(Profile::defaultPath(p.model),error),"MX profile save");check(Profile::load(Profile::defaultPath(),restored,error) && restored.top==original.top && restored.model=="lift","MX save overwrote Lift");
        AppProfiles catalog;catalog.profiles.insert("firefox.desktop",original);check(catalog.resolve("firefox.desktop",p).model==p.model,"app profile crossed mouse models");
        check(AppProfiles::defaultPath()!=AppProfiles::defaultPath(p.model),"app catalogs collide");
        Hidpp::ProbeResult probe;probe.devices={lift,mx};check(Recovery::findUnique(probe,"mx-unit")==1,"MX recovery not supported");
        QVector<QPair<int,bool>> events;Buttons::Router router(map,[&](int key,bool down){events.append({key,down});});router.update({0xc3});router.update({});
        check(events==QVector<QPair<int,bool>>{{KEY_LEFTMETA,true},{KEY_LEFTMETA,false}},"MX shortcut release");
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}return 0;
}
