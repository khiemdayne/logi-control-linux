#include "uinput_sink.h"
#include "button_actions.h"
#include "shortcut.h"
#include <linux/uinput.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <cstring>
#include <cerrno>
#include <stdexcept>
#include <QDir>
#include <QRegularExpression>
namespace Buttons {
static void ensure(bool ok,const char *operation){if(!ok)throw std::runtime_error(QString("%1: %2").arg(operation,QString::fromLocal8Bit(std::strerror(errno))).toStdString());}
int InputSink::create(bool isMouse){
    int fd=::open("/dev/uinput",O_WRONLY|O_CLOEXEC);
    ensure(fd>=0,"Cannot open /dev/uinput");
    try {
        ensure(ioctl(fd,UI_SET_EVBIT,EV_KEY)==0,"Set key capability");
        if(isMouse){
            for(int code:{BTN_MIDDLE,BTN_SIDE,BTN_EXTRA})ensure(ioctl(fd,UI_SET_KEYBIT,code)==0,"Set mouse capability");
            // REL_X/Y and BTN_LEFT identify a mouse to libinput; no movement or left click is emitted.
            ensure(ioctl(fd,UI_SET_KEYBIT,BTN_LEFT)==0,"Set mouse classification");
            ensure(ioctl(fd,UI_SET_EVBIT,EV_REL)==0,"Set relative capability");
            ensure(ioctl(fd,UI_SET_RELBIT,REL_X)==0 && ioctl(fd,UI_SET_RELBIT,REL_Y)==0,"Set mouse axes");
        }else {
            for(int code:Shortcut::supportedKeys())ensure(ioctl(fd,UI_SET_KEYBIT,code)==0,"Set keyboard capability");
            for(int code:{KEY_PLAYPAUSE,KEY_VOLUMEUP,KEY_VOLUMEDOWN})ensure(ioctl(fd,UI_SET_KEYBIT,code)==0,"Set media capability");
        }
        uinput_setup setup{};setup.id.bustype=BUS_VIRTUAL;setup.id.vendor=0x0001;setup.id.product=isMouse?0x0001:0x0002;
        std::strncpy(setup.name,isMouse?"Lift Control buttons":"Lift Control keyboard",UINPUT_MAX_NAME_SIZE-1);
        ensure(ioctl(fd,UI_DEV_SETUP,&setup)==0,"Configure virtual input");
        ensure(ioctl(fd,UI_DEV_CREATE)==0,"Create virtual input");
        return fd;
    }catch(...){::close(fd);throw;}
}
InputSink::InputSink(){mouse=create(true);try{keyboard=create(false);}catch(...){ioctl(mouse,UI_DEV_DESTROY);::close(mouse);mouse=-1;throw;}}
InputSink::~InputSink(){for(int fd:{mouse,keyboard})if(fd>=0){ioctl(fd,UI_DEV_DESTROY);::close(fd);}}
void InputSink::send(int key,bool down){
    const bool isMouse=key==BTN_MIDDLE||key==BTN_SIDE||key==BTN_EXTRA;
    const int fd=isMouse?mouse:keyboard;
    input_event event{};event.type=EV_KEY;event.code=static_cast<unsigned short>(key);event.value=down?1:0;
    ensure(::write(fd,&event,sizeof(event))==sizeof(event),"Write virtual key");
    event={};event.type=EV_SYN;event.code=SYN_REPORT;
    ensure(::write(fd,&event,sizeof(event))==sizeof(event),"Synchronize virtual input");
}
QString InputSink::eventPath(bool isMouse)const{
    char name[128]{};ensure(ioctl(isMouse?mouse:keyboard,UI_GET_SYSNAME(sizeof(name)),name)>=0,"Find virtual input sysname");
    const QString sysname=QString::fromLocal8Bit(name);
    if(!QRegularExpression("^input[0-9]+$").match(sysname).hasMatch())throw std::runtime_error("Invalid virtual input sysname");
    const auto entries=QDir("/sys/class/input/"+sysname).entryList({"event*"},QDir::Dirs|QDir::System|QDir::NoDotAndDotDot);
    if(entries.size()!=1)return {};
    return "/dev/input/"+entries.first();
}
QString checkInput(){try{InputSink sink;return {};}catch(const std::exception &e){return QString::fromUtf8(e.what());}}
}
