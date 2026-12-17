#include "shortcut.h"
#include "button_actions.h"
#include "profile.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <linux/input-event-codes.h>
#include <stdexcept>
#include <iostream>
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    try {
        QVector<int> keys;QString error;
        check(Shortcut::parse("Ctrl+Shift+C",keys,error) && keys==QVector<int>({KEY_LEFTCTRL,KEY_LEFTSHIFT,KEY_C}),"Ctrl+Shift+C encoding");
        check(Shortcut::parse("Alt+Tab",keys,error) && keys==QVector<int>({KEY_LEFTALT,KEY_TAB}),"Alt+Tab encoding");
        check(Shortcut::parse("Meta+Left",keys,error) && keys==QVector<int>({KEY_LEFTMETA,KEY_LEFT}),"Super key encoding");
        for(const auto &alias:{"Meta","Win","Super","Windows"," win "})check(Shortcut::parse(alias,keys,error) && keys==QVector<int>{KEY_LEFTMETA},"standalone Windows key rejected");
        check(Shortcut::parse("Win+D",keys,error) && keys==QVector<int>({KEY_LEFTMETA,KEY_D}),"Win shortcut alias rejected");
        Profile winProfile;winProfile.forward="Shortcut:Meta";QVector<QPair<int,bool>> winEvents;
        Buttons::Router winRouter(Buttons::mappings(winProfile),[&](int key,bool down){winEvents.append({key,down});});
        winRouter.update({0x56});winRouter.update({});
        check(winEvents==QVector<QPair<int,bool>>({{KEY_LEFTMETA,true},{KEY_LEFTMETA,false}}),"standalone Windows key not released");
        check(Shortcut::parse("F12",keys,error) && keys==QVector<int>({KEY_F12}),"F12 encoding");
        for(const auto &invalid:{"","Ctrl+","Ctrl+C, Ctrl+V","Ctrl+!","Ctrl+Num+1","Meta+","Meta+Meta","Win+Unknown"})check(!Shortcut::parse(invalid,keys,error),"unsupported sequence accepted");
        Profile profile;profile.top="Shortcut:Alt+Tab";profile.back="Shortcut:Ctrl+C";profile.forward="Shortcut:Ctrl+V";
        QVector<QPair<int,bool>> events;
        Buttons::Router router(Buttons::mappings(profile),[&](int key,bool down){events.append({key,down});});
        router.update({0x53});check(events==QVector<QPair<int,bool>>({{KEY_LEFTCTRL,true},{KEY_C,true}}),"modifier press order");
        router.update({0x53,0x56});check(events.last()==qMakePair(int(KEY_V),true) && events.size()==3,"shared modifier pressed twice");
        router.update({0x56});check(events.last()==qMakePair(int(KEY_C),false) && events.size()==4,"shared modifier released too early");
        router.releaseAll();check(events==QVector<QPair<int,bool>>({{KEY_LEFTCTRL,true},{KEY_C,true},{KEY_V,true},{KEY_C,false},{KEY_V,false},{KEY_LEFTCTRL,false}}),"shortcut cleanup order");
        events.clear();router.update({0x53});router.update({0x56});check(events==QVector<QPair<int,bool>>({{KEY_LEFTCTRL,true},{KEY_C,true},{KEY_C,false},{KEY_V,true}}),"shortcut transition lost shared Ctrl");router.releaseAll();
        QTemporaryDir temp;check(temp.isValid(),"temporary directory unavailable");const auto path=temp.path()+"/profile.json";
        check(profile.save(path,error),"shortcut profile save");Profile restored;check(Profile::load(path,restored,error) && restored.back==profile.back && restored.forward==profile.forward && restored.top==profile.top,"shortcut profile roundtrip");
        QFile f(path);check(f.open(QIODevice::WriteOnly),"fixture write");f.write("{\"version\":1,\"dpi\":1000,\"back\":\"Back\",\"forward\":\"Forward\",\"middle\":\"Middle click\"}");f.close();
        check(Profile::load(path,restored,error) && restored.back=="Back" && restored.top=="Native DPI","version 1 migration");
        restored.back="Shortcut:";check(!restored.save(path,error),"empty shortcut saved");
        Profile unchanged;check(Profile::load(path,unchanged,error) && unchanged.back=="Back","invalid shortcut overwrote saved file");
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
