#include "app_profiles.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <iostream>
#include <stdexcept>
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
 QCoreApplication app(argc,argv);
 try {
    QTemporaryDir temp;check(temp.isValid(),"temp dir");const auto path=temp.path()+"/profiles.json";QString error;
    AppProfiles store;Profile browser;browser.back="Shortcut:Ctrl+Shift+Tab";browser.dpi=4000;browser.gestures=true;
    store.profiles.insert("firefox.desktop",browser);check(store.save(path,error),"save app profiles");
    AppProfiles loaded;check(loaded.load(path,error) && loaded.profiles.size()==1 && loaded.profiles["firefox.desktop"].back==browser.back,"catalog roundtrip");
    Profile fallback;fallback.dpi=1400;check(loaded.resolve("firefox.desktop",fallback).dpi==1400 && loaded.resolve("firefox.desktop",fallback).gestures,"app DPI must remain global");
    check(loaded.resolve("unknown.desktop",fallback).back==fallback.back,"unknown app fallback");
    for(const auto &bad:{"../../evil.desktop","firefox","/tmp/app.desktop","app.desktop\n"})check(!AppProfiles::validId(bad),"invalid app ID accepted");
    QFile file(path);check(file.open(QIODevice::WriteOnly),"open corruption fixture");file.write("{\"version\":1,\"profiles\":{\"../../bad.desktop\":{}}}");file.close();
    check(!loaded.load(path,error) && loaded.profiles.contains("firefox.desktop"),"invalid catalog replaced good in-memory profiles");
    store.profiles.insert("bad.desktop",Profile{});store.profiles["bad.desktop"].back="Shortcut:";check(!store.save(path,error),"invalid shortcut catalog saved");
 }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
 return 0;
}
