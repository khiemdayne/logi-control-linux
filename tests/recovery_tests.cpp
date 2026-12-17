#include "recovery.h"
#include <QCoreApplication>
#include <iostream>
#include <stdexcept>
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    try {
        Hidpp::Device original;original.name="Lift";original.unitId="12345678";original.path="/dev/hidraw3";original.slot=2;original.dpi=1000;original.supportedDpi={400,1000};
        Hidpp::Device returned=original;returned.path="/dev/hidraw7";returned.slot=3;returned.dpi=400;
        Hidpp::Device other=original;other.unitId="87654321";
        Hidpp::ProbeResult p;p.devices={other};check(Recovery::findUnique(p,original.unitId)==-1,"different Lift selected");
        p.devices.append(returned);check(Recovery::findUnique(p,original.unitId)==1,"new HID node not recognized");
        p.devices.append(returned);check(Recovery::findUnique(p,original.unitId)==-2,"duplicate identity accepted");
        check(Recovery::findUnique(p,{})==-1,"empty identity accepted");
        Profile profile;std::atomic_bool stop{false};int runs=0,probes=0,writes=0;QVector<int> delays;
        Recovery::Hooks hooks;
        hooks.run=[&](const Hidpp::Device &d){
            ++runs;
            Hidpp::SessionResult result;result.device=d;
            if(runs==1){result.wasActive=true;result.reconnectable=true;result.error="disconnected";}
            else check(d.path==returned.path && d.slot==3 && d.dpi==1000,"recovery used stale path, slot or DPI");
            return result;
        };
        hooks.wait=[&](int ms){delays.append(ms);return true;};hooks.waiting=[](int){};
        hooks.probe=[&]{++probes;Hidpp::ProbeResult r;r.devices={other};if(probes==2)r.devices.append(returned);return r;};
        hooks.applyDpi=[&](const Hidpp::Device &d,int dpi){++writes;check(d.unitId==original.unitId && dpi==1000,"DPI written to wrong device");Hidpp::ApplyResult r;r.success=true;r.dpi=dpi;return r;};
        check(Recovery::supervise(original,profile,stop,hooks).isEmpty() && runs==2 && probes==2 && writes==1 && delays==QVector<int>({1000,2000}),"recovery sequence failed");
        runs=0;delays.clear();
        hooks.run=[&](const Hidpp::Device &d){Hidpp::SessionResult r;r.device=d;++runs;if(runs<=8){r.wasActive=true;r.activeMs=60000;r.reconnectable=true;r.error="transient disconnect";}return r;};
        hooks.probe=[&]{Hidpp::ProbeResult r;auto candidate=original;r.devices={candidate};return r;};
        check(Recovery::supervise(original,profile,stop,hooks).isEmpty() && runs==9 && delays.size()==8,"stable sessions exhausted lifetime retry budget");
        for(int delay:delays)check(delay==1000,"stable session did not reset backoff");
        runs=probes=writes=0;delays.clear();
        hooks.run=[&](const Hidpp::Device &d){++runs;Hidpp::SessionResult r;r.device=d;r.error="lost";r.wasActive=true;r.reconnectable=true;return r;};
        hooks.probe=[&]{++probes;return Hidpp::ProbeResult{};};
        check(!Recovery::supervise(original,profile,stop,hooks).isEmpty() && probes==6 && delays.last()==30000 && writes==0,"retry budget not enforced");
        probes=0;delays.clear();
        hooks.wait=[&](int ms){delays.append(ms);stop=true;return false;};
        check(Recovery::supervise(original,profile,stop,hooks).isEmpty() && probes==0,"stop did not cancel waiting");stop=false;
        hooks.wait=[](int){return true;};hooks.probe=[&]{++probes;Hidpp::ProbeResult r;r.accessDenied=true;return r;};
        check(!Recovery::supervise(original,profile,stop,hooks).isEmpty() && probes==1,"permission error retried indefinitely");
        probes=0;hooks.run=[&](const Hidpp::Device &d){Hidpp::SessionResult r;r.device=d;r.error="invalid profile";r.wasActive=true;return r;};
        check(!Recovery::supervise(original,profile,stop,hooks).isEmpty() && probes==0,"permanent error retried");
        hooks.run=[&](const Hidpp::Device &d){Hidpp::SessionResult r;r.device=d;r.error="lost";r.reconnectable=true;return r;};
        check(!Recovery::supervise(original,profile,stop,hooks).isEmpty() && probes==0,"initial startup failure retried");
        hooks.run=[&](const Hidpp::Device &d){Hidpp::SessionResult r;r.device=d;r.error="lost";r.reconnectable=true;r.wasActive=true;return r;};
        auto noIdentity=original;noIdentity.unitId.clear();
        check(!Recovery::supervise(noIdentity,profile,stop,hooks).isEmpty() && probes==0,"identity-less recovery attempted");
        hooks.probe=[&]{++probes;Hidpp::ProbeResult r;r.devices={returned};return r;};
        hooks.applyDpi=[](const Hidpp::Device &,int){Hidpp::ApplyResult r;r.error="write uncertain";return r;};
        check(!Recovery::supervise(original,profile,stop,hooks).isEmpty() && probes==1,"uncertain DPI write retried");
        stop=false;probes=0;
        hooks.run=[&](const Hidpp::Device &d){Hidpp::SessionResult r;r.device=d;r.error="restore failed";r.reconnectable=true;r.wasActive=true;r.restoreComplete=false;return r;};
        hooks.wait=[&](int){stop=true;return false;};
        check(Recovery::supervise(original,profile,stop,hooks).contains("restore failed") && probes==0,"cancelling recovery hid failed restoration");
        stop=false;runs=0;hooks.wait=[](int){return true;};
        auto cleanReturn=returned;cleanReturn.dpi=1000;
        hooks.probe=[&]{Hidpp::ProbeResult r;r.devices={cleanReturn};return r;};
        hooks.run=[&](const Hidpp::Device &d){Hidpp::SessionResult r;r.device=d;++runs;if(runs==1){r.error="restore failed";r.wasActive=true;r.restoreComplete=false;r.reconnectable=true;}else {r.wasActive=true;r.restoreComplete=true;}return r;};
        check(Recovery::supervise(original,profile,stop,hooks).isEmpty() && runs==2,"verified new session did not clear old restoration error");
        runs=0;hooks.run=[&](const Hidpp::Device &d){Hidpp::SessionResult r;r.device=d;++runs;if(runs==1){r.error="restore failed";r.wasActive=true;r.restoreComplete=false;r.reconnectable=true;}else {stop=true;}return r;};
        check(Recovery::supervise(original,profile,stop,hooks).contains("restore failed"),"unstarted retry cleared unresolved restoration error");
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
