#include "hidpp.h"
#include "button_actions.h"
#include "gestures.h"
#include "ring_actions.h"
#include "shortcut.h"
#include "uinput_sink.h"
#include <QThread>
#include <QJsonArray>
#include <QLockFile>
#include <QStandardPaths>
#include <memory>
#include <algorithm>
#include <linux/input-event-codes.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>
#include <stdexcept>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <linux/hidraw.h>

namespace Hidpp {
class PermissionError : public std::runtime_error { public: using std::runtime_error::runtime_error; };
static void ioFailure(const char *message){
    const int code=errno;
    if(code==ENOENT || code==ENODEV || code==ENXIO || code==EIO)throw ConnectionError(message);
    if(code==EACCES || code==EPERM)throw PermissionError(message);
    throw std::runtime_error(message);
}
static quint8 byte(const QByteArray &a, int i) { return quint8(a.at(i)); }
static void require(bool ok, const char *message) { if (!ok) throw std::runtime_error(message); }
bool Device::isLift() const { return name.contains(QRegularExpression("\\blift\\b", QRegularExpression::CaseInsensitiveOption)); }
bool Device::isMxMaster4() const {return name.compare("MX Master 4",Qt::CaseInsensitive)==0;}
bool Device::isSupported() const {return isLift() || isMxMaster4();}
QString Device::model() const {return isMxMaster4()?"mx-master-4":isLift()?"lift":QString();}
// Control names cross-checked against Solaar special_keys.py CONTROL (not TASK).
QString controlName(int cid){
    switch(cid){case 0x52:return "Nhấn con lăn";case 0x53:return "Nút Quay lại";case 0x56:return "Nút Tiến tới";case 0xfd:return "Nút DPI gần con lăn";case 0xc3:return "Nút gesture ngón cái";case 0xc4:return "Nút SmartShift";case 0x1a0:return "Nút Haptic";default:return QString("Nút 0x%1").arg(cid,0,16);}
}
QByteArray makeReport(quint8 slot, quint8 feature, quint8 function, const QByteArray &parameters, quint8 softwareId) {
    require(parameters.size() <= 16 && function <= 15 && softwareId >= 1 && softwareId <= 15, "Invalid request");
    QByteArray result(20, '\0'); result[0]=0x11; result[1]=char(slot); result[2]=char(feature); result[3]=char((function<<4)|softwareId);
    for(int i=0;i<parameters.size();++i) result[4+i]=parameters[i];
    return result;
}
int matchReply(const QByteArray &q, const QByteArray &r) {
    if(q.size()!=20 || r.size()<7 || (byte(r,0)!=0x10 && byte(r,0)!=0x11)) return 0;
    if((byte(r,0)==0x10 && r.size()!=7)||(byte(r,0)==0x11 && r.size()!=20)||r[1]!=q[1])return 0;
    if((byte(r,2)==0xff || byte(r,2)==0x8f) && r[3]==q[2] && r[4]==q[3])return -1;
    return r[2]==q[2] && r[3]==q[3] ? 1 : 0;
}
QVector<int> parseDpiList(const QByteArray &payload) {
    require(payload.size() >= 5 && byte(payload,0) == 0, "Invalid DPI capabilities");
    QVector<int> words;
    bool terminated=false;
    for(int i=1;i+1<payload.size();i+=2) {
        const int word=(byte(payload,i)<<8)|byte(payload,i+1);
        if(word==0){terminated=true;break;}
        words.append(word);
    }
    require(terminated && !words.isEmpty(), "Incomplete DPI capabilities");
    QVector<int> values;
    if(words.size()==3 && words[1]>0xe000) {
        const int low=words[0], step=words[1]-0xe000, high=words[2];
        require(low>0 && high>=low && high<0xe000 && (high-low)%step==0, "Invalid DPI range");
        for(int n=low;n<=high;n+=step)values.append(n);
    } else {
        int previous=0;
        for(int n:words){require(n>previous && n<0xe000,"Invalid DPI list");values.append(n);previous=n;}
    }
    return values;
}
int writeDpi(const Exchange &exchange, quint8 slot, int value,const QString &expectedUnit) {
    // Re-identify the device and resolve features for this connection.
    const auto device=inspect(exchange,slot);
    require(device.isSupported(),"Unsupported Logitech mouse");
    require(expectedUnit.isEmpty() || device.unitId==expectedUnit,"Device identity changed; scan again");
    require(device.dpiFeature>0 && device.supportedDpi.contains(value),"DPI is not supported by this device");
    QByteArray payload;payload.append(char(0));payload.append(char(value>>8));payload.append(char(value));
    exchange(slot,quint8(device.dpiFeature),3,payload);
    // A write acknowledgement alone cannot establish that the value took effect.
    const auto read=exchange(slot,quint8(device.dpiFeature),2,QByteArray(1,'\0'));
    require(read.size()>=3 && read[0]==0,"DPI written but read-back failed; device state unknown");
    const int actual=(byte(read,1)<<8)|byte(read,2);
    require(actual==value,"DPI read-back differs; device state may have changed");
    return actual;
}
Device inspect(const Exchange &exchange, quint8 slot) {
    Device result; result.slot=slot;
    const char challenge = char(QRandomGenerator::global()->bounded(1,256));
    const auto ping=exchange(slot,0,1,QByteArray(2,'\0')+challenge);
    require(ping.size()>=3 && byte(ping,0)>=2 && ping[2]==challenge,"Not a responding HID++ 2 device");
    result.protocol=QString::number(byte(ping,0))+"."+QString::number(byte(ping,1));
    auto feature=[&](quint16 id){QByteArray p;p.append(char(id>>8));p.append(char(id));const auto r=exchange(slot,0,0,p);require(r.size()>=3,"Truncated feature response");return byte(r,0);};
    const auto nameFeature=feature(0x0005);
    require(nameFeature!=0,"Device name feature unavailable");
    const auto length=exchange(slot,nameFeature,0,{});require(!length.isEmpty(),"Missing name length");
    const int count=byte(length,0);require(count>0 && count<=128,"Invalid device name length");
    QByteArray name;
    while(name.size()<count){const auto chunk=exchange(slot,nameFeature,1,QByteArray(1,char(name.size())));require(!chunk.isEmpty(),"Empty name chunk");name+=chunk.left(count-name.size());}
    result.name=QString::fromUtf8(name);
    try {
        const auto firmware=feature(0x0003);
        if(firmware){
            const auto info=exchange(slot,firmware,0,{});
            if(info.size()>=5){const auto id=info.mid(1,4);if(id!=QByteArray(4,'\0') && id!=QByteArray(4,char(0xff)))result.unitId=QString::fromLatin1(id.toHex());}
        }
    }catch(const std::exception &){}
    try {
        const auto controls=feature(0x1b04);
        if(controls){
            const auto count=exchange(slot,controls,0,{});
            require(!count.isEmpty() && byte(count,0)<=64,"Invalid control count");
            QVector<Control> items;
            for(int i=0;i<byte(count,0);++i){
                const auto data=exchange(slot,controls,1,QByteArray(1,char(i)));
                require(data.size()>=9,"Truncated control info");
                Control c;c.cid=(byte(data,0)<<8)|byte(data,1);c.task=(byte(data,2)<<8)|byte(data,3);
                c.flags=byte(data,4)|(byte(data,8)<<8);c.group=byte(data,6);c.groupMask=byte(data,7);
                QByteArray cid;cid.append(char(c.cid>>8));cid.append(char(c.cid));
                const auto reporting=exchange(slot,controls,2,cid);
                require(reporting.size()>=5 && reporting.left(2)==cid,"Invalid reporting info");
                c.reporting=byte(reporting,2);c.mappedTo=(byte(reporting,3)<<8)|byte(reporting,4);
                items.append(c);
            }
            result.controlsFeature=controls;result.controls=items;
        }
    }catch(const std::exception &){}
    // Optional telemetry must not hide a successfully identified device.
    try {
        const auto battery=feature(0x1004);
        if(battery){
            const auto caps=exchange(slot,battery,0,{});
            const auto data=exchange(slot,battery,1,{});
            // Capabilities byte 1 bit 1 advertises state-of-charge reporting.
            if(caps.size()>=2 && data.size()>=4) {
                if((byte(caps,1)&2) && byte(data,0)<=100)result.batteryPercent=byte(data,0);
                else {
                    const auto level=byte(data,1)&byte(caps,0);
                    result.batteryLevel=(level&8)?"Đầy":(level&4)?"Tốt":(level&2)?"Thấp":(level&1)?"Sắp hết":"";
                }
            }
        }else{
            const auto legacy=feature(0x1000);
            if(legacy){const auto data=exchange(slot,legacy,0,{});if(data.size()>=3 && byte(data,0)>0 && byte(data,0)<=100)result.batteryPercent=byte(data,0);}
        }
    }catch(const std::exception &){}
    try {
        const auto dpi=feature(0x2201);
        if(dpi){const auto data=exchange(slot,dpi,2,QByteArray(1,'\0'));if(data.size()>=3 && data[0]==0){result.dpi=(byte(data,1)<<8)|byte(data,2);result.dpiFeature=dpi;}}
    }catch(const std::exception &){}
    if(result.dpiFeature) {
        try { result.supportedDpi=parseDpiList(exchange(slot,quint8(result.dpiFeature),1,QByteArray(1,'\0'))); }
        catch(const std::exception &) {}
    }
    return result;
}

bool hasLongOutputReport(const QByteArray &descriptor) {
        // HID short-item parser; keep globals and their push/pop stack.
        struct Globals{unsigned page=0,id=0,size=0,count=0;} g;
        QVector<Globals> stack;
        unsigned bits=0;
        for(unsigned i=0;i<unsigned(descriptor.size());){
            const unsigned tag=quint8(descriptor[i++]);
            if(tag==0xfe){if(i+2>unsigned(descriptor.size()))return false;unsigned n=quint8(descriptor[i]);i+=2;if(i+n>unsigned(descriptor.size()))return false;i+=n;continue;}
            unsigned n=tag&3;if(n==3)n=4;if(i+n>unsigned(descriptor.size()))return false;
            unsigned value=0;for(unsigned k=0;k<n;++k)value|=unsigned(quint8(descriptor[i++]))<<(8*k);
            switch(tag&0xfc){
            case 0x04:g.page=value;break;case 0x74:g.size=value;break;case 0x84:g.id=value;break;case 0x94:g.count=value;break;
            case 0xa4:stack.append(g);break;case 0xb4:if(stack.isEmpty())return false;g=stack.takeLast();break;
            case 0x90:if(g.id==0x11 && g.page>=0xff00 && g.size<=32 && g.count<=4096)bits+=g.size*g.count;break;
            }
        }
        return bits==19*8;
}

class RawTransport {
    int fd=-1;
    quint8 sequence=0;
    std::function<void(const QByteArray &)> notification;
public:
    explicit RawTransport(const QString &path){
        fd=::open(QFile::encodeName(path).constData(),O_RDWR|O_NONBLOCK|O_CLOEXEC);
        if(fd<0)ioFailure(std::strerror(errno));
    }
    ~RawTransport(){if(fd>=0)::close(fd);}
    RawTransport(const RawTransport &)=delete;
    RawTransport &operator=(const RawTransport &)=delete;
    bool hasLongReport(){
        hidraw_devinfo info{};
        if(ioctl(fd,HIDIOCGRAWINFO,&info)<0 || info.vendor!=0x046d)return false;
        int size=0;if(ioctl(fd,HIDIOCGRDESCSIZE,&size)<0 || size<=0 || size>HID_MAX_DESCRIPTOR_SIZE)return false;
        hidraw_report_descriptor descriptor{};descriptor.size=unsigned(size);
        if(ioctl(fd,HIDIOCGRDESC,&descriptor)<0)return false;
        return hasLongOutputReport(QByteArray(reinterpret_cast<const char *>(descriptor.value),int(descriptor.size)));
    }
    void setNotifications(std::function<void(const QByteArray &)> callback){notification=std::move(callback);}
    QByteArray nextReport(int timeoutMs){
        pollfd p{fd,POLLIN,0};const int rc=::poll(&p,1,timeoutMs);
        if(rc<0 && errno==EINTR)return {};
        require(rc>=0,"HID poll failed");
        if(!rc)return {};
        if(p.revents&(POLLERR|POLLHUP|POLLNVAL))throw ConnectionError("HID device disconnected");
        char data[64];const auto n=::read(fd,data,sizeof(data));
        if(n<0 && (errno==EAGAIN || errno==EINTR))return {};
        if(n<=0)throw ConnectionError("HID read failed or disconnected");return QByteArray(data,int(n));
    }
    QByteArray exchange(quint8 slot,quint8 feature,quint8 function,const QByteArray &parameters){
        sequence=quint8(sequence%15+1);
        const auto request=makeReport(slot,feature,function,parameters,sequence);
        const auto written=::write(fd,request.constData(),size_t(request.size()));
        if(written<0)ioFailure(std::strerror(errno));
        require(written==request.size(),"Incomplete HID write");
        QElapsedTimer timer;timer.start();
        while(timer.elapsed()<500){
            pollfd p{fd,POLLIN,0};const int ready=::poll(&p,1,int(500-timer.elapsed()));
            if(ready<0){if(errno==EINTR)continue;ioFailure(std::strerror(errno));}
            if(ready==0)break;
            if(p.revents&(POLLERR|POLLHUP|POLLNVAL))throw ConnectionError("HID device disconnected");
            char buffer[64];const auto n=::read(fd,buffer,sizeof(buffer));
            if(n<0){if(errno==EAGAIN||errno==EINTR)continue;ioFailure(std::strerror(errno));}
            if(n<=0)throw ConnectionError("HID device disconnected");
            const QByteArray reply(buffer,int(n));const int matched=matchReply(request,reply);
            if(matched<0){
                if(byte(reply,2)==0x8f && byte(reply,5)==0x08)throw ConnectionError("HID++ device is offline");
                throw std::runtime_error(QString("HID++ error 0x%1").arg(byte(reply,5),2,16,QChar('0')).toStdString());
            }
            if(matched>0)return reply.mid(4);
            if(notification)notification(reply);
        }
        throw TimeoutError(QString("HID++ timeout slot=%1 feature=%2 function=%3 (device may be asleep)").arg(slot).arg(feature).arg(function).toStdString());
    }
};
ApplyResult applyDpi(const Device &device,int value) {
    ApplyResult result;
    try {
        QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/lift-control-buttons.lock");lock.setStaleLockTime(0);
        require(lock.tryLock(),"Another Lift Control operation is running");
        require(device.isSupported() && device.slot>0,"No supported mouse selected");
        require(QRegularExpression("^/dev/hidraw[0-9]+$").match(device.path).hasMatch(),"Invalid HID path");
        RawTransport transport(device.path);
        require(transport.hasLongReport(),"HID++ interface changed; scan again");
        result.dpi=writeDpi([&](quint8 s,quint8 f,quint8 fn,const QByteArray &p){return transport.exchange(s,f,fn,p);},device.slot,value,device.unitId);
        result.success=true;
    } catch(const std::exception &e) {result.error=QString::fromUtf8(e.what());}
    return result;
}
void setDiverted(const Exchange &exchange,int slot,int feature,int cid,bool enabled,bool rawXY){
    require(slot>0 && slot<=255 && feature>0 && feature<=255 && cid>0 && cid<=65535,"Invalid diversion target");
    QByteArray payload;payload.append(char(cid>>8));payload.append(char(cid));payload.append(char((enabled?3:2)|(rawXY?(enabled?0x30:0x20):0)));payload.append(QByteArray(2,'\0'));
    exchange(quint8(slot),quint8(feature),3,payload);
    const auto read=exchange(quint8(slot),quint8(feature),2,payload.left(2));
    require(read.size()>=5 && read.left(2)==payload.left(2) && bool(byte(read,2)&1)==enabled && (!rawXY || bool(byte(read,2)&0x10)==enabled),"Diversion read-back failed");
}
bool checkButtonSession(const Exchange &exchange,int slot,int feature,const QMap<int,QVector<int>> &mapping,int rawButton,const std::atomic_bool &stop){
    // Retry only read operations. A missed ACK must never repeat a hardware write.
    const auto read=[&](int f,int fn,const QByteArray &payload){
        for(int attempt=0;attempt<3;++attempt){
            if(stop)return QByteArray{};
            try{return exchange(quint8(slot),quint8(f),quint8(fn),payload);}
            catch(const TimeoutError &){if(attempt==2)throw;}
        }
        return QByteArray{};
    };
    const char challenge=char(QRandomGenerator::global()->bounded(1,256));
    const auto ping=read(0,1,QByteArray(2,'\0')+challenge);
    if(stop)return false;
    if(ping.size()<3 || ping[2]!=challenge)throw ConnectionError("Mouse disconnected or unavailable");
    for(auto it=mapping.cbegin();it!=mapping.cend();++it){
        QByteArray cid;cid.append(char(it.key()>>8));cid.append(char(it.key()));
        const auto state=read(feature,2,cid);
        if(stop)return false;
        require(state.size()>=5 && state.left(2)==cid,"Invalid button state during heartbeat");
        if(!(byte(state,2)&1))throw ConnectionError("Mouse button configuration reset");
        require((byte(state,2)&4)==0,"Button configuration changed externally");
        if(bool(byte(state,2)&0x10)!=(it.key()==rawButton))throw ConnectionError("Mouse gesture configuration reset");
    }
    return true;
}
SessionResult runButtons(const Device &device,const Profile &profile,const std::atomic_bool &stop,const std::function<void()> &ready,const std::function<void(const QString &)> &diagnostic,bool includeNative,const std::function<void()> &ringRequest,const std::function<QVector<QVector<int>>()> &pendingActions){
    QElapsedTimer activeTime;
    SessionResult result;QString &error=result.error;QVector<int> changed;int feature=0;
    std::unique_ptr<RawTransport> transport;
    std::unique_ptr<Buttons::InputSink> sink;
    std::unique_ptr<Buttons::Router> router;
    std::unique_ptr<Gestures::Recognizer> gesture;
    const QString lockRoot=QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if(lockRoot.isEmpty()){result.error="No private runtime directory available";return result;}
    QLockFile lock(lockRoot+"/lift-control-buttons.lock");
    lock.setStaleLockTime(0);
    if(!lock.tryLock()){result.error="Another Lift Control button session is running";return result;}
    try {
        QString validation;if(!profile.valid(validation))throw std::runtime_error(validation.toStdString());
        auto mapping=Buttons::mappings(profile,bool(diagnostic) || includeNative);
        require(!mapping.isEmpty(),"All buttons already use their native actions");
        require(QRegularExpression("^/dev/hidraw[0-9]+$").match(device.path).hasMatch(),"Invalid HID path");
        transport=std::make_unique<RawTransport>(device.path);
        require(transport->hasLongReport(),"HID interface changed; scan again");
        Exchange exchange=[&](quint8 s,quint8 f,quint8 fn,const QByteArray &p){return transport->exchange(s,f,fn,p);};
        const auto current=inspect(exchange,device.slot);
        result.device=current;
        require(device.unitId.isEmpty() || device.unitId==current.unitId,"Device identity changed; scan again");
        require(current.isSupported() && current.controlsFeature>0,"Mouse button feature unavailable");feature=current.controlsFeature;
        if(diagnostic)for(const auto &control:current.controls)if((control.cid==0xfd || control.cid==0xc3 || control.cid==0xc4 || control.cid==0x1a0) && (control.flags&0x30)==0x30)mapping.insert(control.cid,{});
        require(profile.model==current.model(),"Profile belongs to a different mouse model");
        Buttons::validatePlan(current,mapping,profile.gestures?profile.gestureButton:0);
        if(stop)return {};
        // Open and create virtual input before suppressing any native buttons.
        if(!diagnostic)sink=std::make_unique<Buttons::InputSink>();
        router=std::make_unique<Buttons::Router>(mapping,[&](int key,bool down){
            if(diagnostic)diagnostic(QString("%1 · %2").arg(down?"PRESS":"RELEASE",Shortcut::name(key)));
            else sink->send(key,down);
        });
        if(profile.gestures)gesture=std::make_unique<Gestures::Recognizer>(profile,mapping.value(profile.gestureButton));
        Ring::Trigger ringTrigger;
        const bool ringEnabled=profile.extraButtons.value(0x1a0)=="Actions Ring";
        QSet<int> lastPressed;
        QElapsedTimer motionLog;motionLog.start();qint64 motionX=0,motionY=0;
        const auto handleReport=[&](const QByteArray &report){
            if(stop)return;
            QSet<int> pressed;
            if(Buttons::decode(report,device.slot,feature,pressed)){
                if(diagnostic && pressed!=lastPressed){
                    QList<int> ordered=pressed.values();std::sort(ordered.begin(),ordered.end());QStringList ids;for(int cid:ordered)ids.append(controlName(cid));
                    diagnostic("BUTTONS · "+(ids.isEmpty()?QString("released"):ids.join(", ")));lastPressed=pressed;
                }
                if(ringEnabled){const bool open=ringTrigger.update(pressed.contains(0x1a0));pressed.remove(0x1a0);if(open && !diagnostic && ringRequest)ringRequest();}
                Gestures::Action action;
                if(gesture){action=gesture->button(pressed.contains(profile.gestureButton));pressed.remove(profile.gestureButton);}
                router->update(pressed);if(action.triggered)router->pulse(action.keys);
            }else if(gesture){int dx,dy;if(Gestures::decodeMotion(report,device.slot,feature,dx,dy)){
                gesture->motion(dx,dy);
                if(diagnostic){motionX+=dx;motionY+=dy;if(motionLog.elapsed()>=200){diagnostic(QString("MOTION · dx=%1 dy=%2").arg(motionX).arg(motionY));motionX=motionY=0;motionLog.restart();}}
            }}
        };
        transport->setNotifications(handleReport);
        // Allow the desktop input stack to discover the newly created devices.
        for(int i=0;i<10 && !stop;++i)QThread::msleep(50);
        for(auto it=mapping.cbegin();it!=mapping.cend() && !stop;++it){
            // Record first: a lost ACK can follow a successful hardware write.
            changed.append(it.key());setDiverted(exchange,device.slot,feature,it.key(),true,profile.gestures && it.key()==profile.gestureButton);
        }
        if(!stop){result.wasActive=true;activeTime.start();ready();}
        QElapsedTimer heartbeat;heartbeat.start();
        while(!stop){
            handleReport(transport->nextReport(100));
            if(!stop && !diagnostic && pendingActions)for(const auto &keys:pendingActions())if(!stop)router->pulse(keys);
            if(heartbeat.elapsed()>=2000 && !stop){
                if(!checkButtonSession(exchange,device.slot,feature,mapping,profile.gestures?profile.gestureButton:0,stop))break;
                heartbeat.restart();
            }
        }
    }catch(const ConnectionError &e){error=QString::fromUtf8(e.what());result.reconnectable=true;}
    catch(const std::exception &e){error=QString::fromUtf8(e.what());}
    if(activeTime.isValid())result.activeMs=activeTime.elapsed();
    // Attempt every restoration even if a preceding one fails.
    if(transport)transport->setNotifications({});
    if(gesture)gesture->cancel();
    if(router){try{router->releaseAll();}catch(const std::exception &e){result.restoreComplete=false;error+="; release: "+QString::fromUtf8(e.what());}}
    if(transport)for(int cid:changed){
        try{setDiverted([&](quint8 s,quint8 f,quint8 fn,const QByteArray &p){return transport->exchange(s,f,fn,p);},device.slot,feature,cid,false,profile.gestures && cid==profile.gestureButton);}
        catch(const std::exception &e){result.restoreComplete=false;error+="; restore button "+QString::number(cid)+": "+QString::fromUtf8(e.what())+" (reconnect the mouse)";}
    }
    return result;
}
QJsonObject verifyControlProtocol(const Exchange &exchange,int slot,int feature,int cid){
    QJsonArray checks;QString error,restoreError;bool touched=false;
    QByteArray control;control.append(char(cid>>8));control.append(char(cid));
    try {
        const auto before=exchange(quint8(slot),quint8(feature),2,control);
        require(before.size()>=5 && before.left(2)==control && (byte(before,2)&0x15)==0,"Button is already diverted");
        const int mapped=(byte(before,3)<<8)|byte(before,4);
        require(mapped==0 || mapped==cid,"Button is already remapped");
        touched=true;
        setDiverted(exchange,slot,feature,cid,true);
        setDiverted(exchange,slot,feature,cid,false);
        checks.append(QJsonObject{{"test","button_diversion_roundtrip"},{"passed",true}});
        setDiverted(exchange,slot,feature,cid,true,true);
        setDiverted(exchange,slot,feature,cid,false,true);
        checks.append(QJsonObject{{"test","gesture_raw_xy_roundtrip"},{"passed",true}});
        const auto after=exchange(quint8(slot),quint8(feature),2,control);
        require(after.size()>=5 && after.left(2)==control && after.mid(2,3)==before.mid(2,3),"Button state was not restored exactly");
        touched=false;checks.append(QJsonObject{{"test","original_state_restored"},{"passed",true}});
    }catch(const std::exception &e){error=QString::fromUtf8(e.what());}
    if(touched){try{setDiverted(exchange,slot,feature,cid,false,true);}catch(const std::exception &e){restoreError=QString::fromUtf8(e.what());}}
    return {{"success",error.isEmpty() && restoreError.isEmpty()},{"checks",checks},{"error",error},{"restoreError",restoreError}};
}
QJsonObject verifyDevice(const Device &device){
    QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/lift-control-buttons.lock");lock.setStaleLockTime(0);
    if(!lock.tryLock())return {{"success",false},{"error","Another Lift Control operation is running"}};
    try {
        require(QRegularExpression("^/dev/hidraw[0-9]+$").match(device.path).hasMatch(),"Invalid HID path");
        RawTransport transport(device.path);require(transport.hasLongReport(),"HID++ interface unavailable");
        Exchange exchange=[&](quint8 slot,quint8 f,quint8 fn,const QByteArray &p){return transport.exchange(slot,f,fn,p);};
        const auto current=inspect(exchange,device.slot);
        require(current.isSupported() && !current.unitId.isEmpty() && current.unitId==device.unitId,"Cannot verify device identity");
        require(current.controlsFeature>0,"Button feature unavailable");
        const int cid=0x53;Buttons::validatePlan(current,Buttons::Mapping{{cid,{BTN_SIDE}}},cid);
        auto report=verifyControlProtocol(exchange,device.slot,current.controlsFeature,cid);
        report.insert("identityVerified",true);
        report.insert("note","Protocol verification only; physical button and desktop behavior are not tested");
        return report;
    }catch(const std::exception &e){return {{"success",false},{"error",QString::fromUtf8(e.what())}};}
}
ProbeResult probe(){
    ProbeResult result;
    QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/lift-control-buttons.lock");lock.setStaleLockTime(0);
    if(!lock.tryLock()){result.busy=true;result.diagnostics.append("Another Lift Control operation is running");return result;}
    QSet<QString> identified;
    for(const auto &node:QDir("/sys/class/hidraw").entryList({"hidraw*"},QDir::Dirs|QDir::System|QDir::NoDotAndDotDot)){
        QFile event("/sys/class/hidraw/"+node+"/device/uevent");if(!event.open(QIODevice::ReadOnly))continue;
        const auto text=QString::fromUtf8(event.readAll());
        const QRegularExpression idPattern("HID_ID=([0-9A-Fa-f]+):([0-9A-Fa-f]+):([0-9A-Fa-f]+)");
        const auto match=idPattern.match(text);if(!match.hasMatch()||match.captured(2).toUInt(nullptr,16)!=0x046d)continue;
        const QString path="/dev/"+node;
        try{
            RawTransport transport(path);if(!transport.hasLongReport())continue;
            const bool receiver=text.contains("Receiver",Qt::CaseInsensitive);
            const bool bluetooth=match.captured(1).toUInt(nullptr,16)==5;
            const int first=receiver?1:(bluetooth?0xff:1), last=receiver?6:first;
            for(int slot=first;slot<=last;++slot){
                try{
                    auto device=inspect([&](quint8 s,quint8 f,quint8 fn,const QByteArray &p){return transport.exchange(s,f,fn,p);},quint8(slot));
                    device.path=path;
                    const auto key=QFileInfo("/sys/class/hidraw/"+node+"/device").canonicalFilePath()+":"+QString::number(slot);
                    if(!identified.contains(key)){identified.insert(key);result.devices.append(device);}
                }catch(const std::exception &e){result.diagnostics.append(path+" slot "+QString::number(slot)+": "+QString::fromUtf8(e.what()));}
            }
        }catch(const PermissionError &e){result.accessDenied=true;result.diagnostics.append(path+": "+QString::fromUtf8(e.what()));}
        catch(const std::exception &e){result.diagnostics.append(path+": "+QString::fromUtf8(e.what()));}
    }
    if(result.devices.isEmpty() && result.diagnostics.isEmpty())result.diagnostics.append("No Logitech HID++ interface found");
    return result;
}
}
