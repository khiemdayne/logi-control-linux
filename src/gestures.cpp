#include "gestures.h"
#include "shortcut.h"
#include <stdexcept>
#include <algorithm>
namespace Gestures {
bool decodeMotion(const QByteArray &r,int slot,int feature,int &dx,int &dy){
    if(r.size()!=20 || quint8(r[0])!=0x11 || quint8(r[1])!=slot || quint8(r[2])!=feature || quint8(r[3])!=0x10)return false;
    auto signed16=[&](int offset){int value=(quint8(r[offset])<<8)|quint8(r[offset+1]);return value>=0x8000?value-0x10000:value;};
    dx=signed16(4);dy=signed16(6);return true;
}
Recognizer::Recognizer(const Profile &p,const QVector<int> &tapKeys):threshold(p.gestureThreshold),tap(tapKeys){
    for(const auto &text:{p.gestureUp,p.gestureDown,p.gestureLeft,p.gestureRight}){
        QVector<int> keys;QString error;if(!Shortcut::parse(text,keys,error))throw std::runtime_error(error.toStdString());directions.append(keys);
    }
}
Action Recognizer::button(bool down){
    if(down==held)return {};
    if(down){held=true;moved=false;x=y=0;direction=-1;return {};}
    Action result;
    if(direction>=0){result.triggered=true;result.keys=directions[direction];}
    else if(!moved){result.triggered=true;result.keys=tap;}
    cancel();return result;
}
void Recognizer::motion(int dx,int dy){
    if(!held || direction>=0)return;
    x=std::clamp(x+dx,qint64(-1000000),qint64(1000000));y=std::clamp(y+dy,qint64(-1000000),qint64(1000000));
    const auto ax=qAbs(x),ay=qAbs(y);
    if(qMax(ax,ay)<threshold)return;
    moved=true;
    // A dominant axis must be at least 1.5x the other axis.
    if(ax*2>=ay*3)direction=x<0?2:3;
    else if(ay*2>=ax*3)direction=y<0?0:1;
}
void Recognizer::cancel(){held=false;moved=false;x=y=0;direction=-1;}
}
