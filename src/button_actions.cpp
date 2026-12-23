#include "button_actions.h"
#include "hidpp.h"
#include "shortcut.h"
#include <algorithm>
#include <linux/input-event-codes.h>
#include <stdexcept>
#include <utility>
namespace Buttons {
static QVector<int> codes(const QString &action){
    if(action.startsWith("Shortcut:")){
        QVector<int> keys;QString error;
        if(!Shortcut::parse(action.mid(9),keys,error))throw std::runtime_error(error.toStdString());return keys;
    }
    if(action=="Back")return {BTN_SIDE};
    if(action=="Forward")return {BTN_EXTRA};
    if(action=="Middle click")return {BTN_MIDDLE};
    if(action=="Play / Pause")return {KEY_PLAYPAUSE};
    if(action=="Volume up")return {KEY_VOLUMEUP};
    if(action=="Volume down")return {KEY_VOLUMEDOWN};
    if(action=="Disabled" || action=="Native DPI" || action=="Actions Ring")return {};
    throw std::runtime_error("Unsupported button action");
}
Mapping mappings(const Profile &profile,bool includeNative){
    Mapping result;
    // Keep buttons with their default action in the native input path.
    for(const auto &entry:QVector<QPair<int,QPair<QString,QString>>>{{0x53,{profile.back,"Back"}},{0x56,{profile.forward,"Forward"}},{0x52,{profile.middle,"Middle click"}}}){
        const auto key=codes(entry.second.first);
        if(includeNative || entry.second.first!=entry.second.second || (profile.gestures && entry.first==profile.gestureButton))result.insert(entry.first,key);
    }
    // Leave the DPI switch in its original hardware mode unless explicitly remapped.
    if(profile.top!="Native DPI" || (profile.gestures && profile.gestureButton==0xfd))result.insert(0xfd,codes(profile.top));
    for(int cid:{0xc3,0xc4,0x1a0}){
        const auto action=profile.extraButtons.value(cid,"Native");
        if(action!="Native" || (profile.gestures && profile.gestureButton==cid))result.insert(cid,action=="Native"?QVector<int>{}:codes(action));
    }
    return result;
}
void validatePlan(const Hidpp::Device &device,const Mapping &mapping,int gestureButton){
    if(!device.isSupported() || device.controlsFeature<=0)throw std::runtime_error("Lift button feature unavailable");
    if(mapping.isEmpty())throw std::runtime_error("All buttons already use their native actions");
    for(auto it=mapping.cbegin();it!=mapping.cend();++it){
        if(it.key()!=0xfd && it.key()!=0x52 && it.key()!=0x53 && it.key()!=0x56 && it.key()!=0xc3 && it.key()!=0xc4 && it.key()!=0x1a0)throw std::runtime_error("Unsupported physical button");
        bool found=false;
        for(const auto &control:device.controls)if(control.cid==it.key()){
            if(control.cid==gestureButton && !(control.flags&0x100))throw std::runtime_error("Button does not support raw movement gestures");
            if((control.flags&0x30)!=0x30)throw std::runtime_error("Button is not reprogrammable and divertable");
            if((control.reporting&0x15)!=0 || (control.mappedTo!=0 && control.mappedTo!=control.cid))throw std::runtime_error("Button is managed by another configuration; restore it first");
            found=true;break;
        }
        if(!found)throw std::runtime_error("Requested button is unavailable");
    }
}
bool decode(const QByteArray &report,int slot,int feature,QSet<int> &pressed){
    if(report.size()!=20 || quint8(report[0])!=0x11 || quint8(report[1])!=slot || quint8(report[2])!=feature || report[3]!=0)return false;
    QSet<int> next;bool ended=false;
    for(int i=4;i<12;i+=2){
        const int cid=(quint8(report[i])<<8)|quint8(report[i+1]);
        if(cid==0){ended=true;continue;}
        if(ended || next.contains(cid))return false;
        next.insert(cid);
    }
    pressed=next;return true;
}
Router::Router(Mapping keys,Emit emitEvent):mapping(std::move(keys)),output(std::move(emitEvent)){}
void Router::update(const QSet<int> &pressed){
    QMap<int,int> oldCounts,newCounts;
    for(int cid:down)for(int key:mapping.value(cid))++oldCounts[key];
    QSet<int> relevant;
    for(int cid:pressed)if(mapping.contains(cid)){relevant.insert(cid);for(int key:mapping.value(cid))++newCounts[key];}
    QVector<int> releases,presses;
    for(auto it=oldCounts.cbegin();it!=oldCounts.cend();++it)if(!newCounts.contains(it.key()))releases.append(it.key());
    for(auto it=newCounts.cbegin();it!=newCounts.cend();++it)if(!oldCounts.contains(it.key()))presses.append(it.key());
    // Release ordinary keys before modifiers; press modifiers before ordinary keys.
    std::stable_sort(releases.begin(),releases.end(),[](int a,int b){return Shortcut::isModifier(a)<Shortcut::isModifier(b);});
    std::stable_sort(presses.begin(),presses.end(),[](int a,int b){return Shortcut::isModifier(a)>Shortcut::isModifier(b);});
    for(int key:releases)output(key,false);
    for(int key:presses)output(key,true);
    down=relevant;
}
void Router::releaseAll(){update({});}
void Router::pulse(const QVector<int> &keys){
    const auto previous=down;mapping.insert(-1,keys);auto pressed=previous;pressed.insert(-1);
    update(pressed);update(previous);mapping.remove(-1);
}
}
