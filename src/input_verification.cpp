#include "input_verification.h"
#include "uinput_sink.h"
#include "button_actions.h"
#include <QElapsedTimer>
#include <QThread>
#include <QJsonArray>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <memory>
namespace {
void require(bool ok,const char *message){if(!ok)throw std::runtime_error(message);}
class Capture {
    int fd=-1;
public:
    Capture(const Buttons::InputSink &sink,bool mouse){
        QElapsedTimer timer;timer.start();
        while(timer.elapsed()<3000){
            const auto path=sink.eventPath(mouse);
            if(!path.isEmpty())fd=::open(path.toLocal8Bit().constData(),O_RDONLY|O_NONBLOCK|O_CLOEXEC);
            if(fd>=0)break;
            QThread::msleep(25);
        }
        require(fd>=0,"Cannot read own virtual event node (check permissions); no test keys were sent");
        if(ioctl(fd,EVIOCGRAB,1)<0){::close(fd);fd=-1;throw std::runtime_error("Cannot isolate own virtual input; no test keys were sent");}
    }
    ~Capture(){if(fd>=0){ioctl(fd,EVIOCGRAB,0);::close(fd);}}
    void expect(const QVector<QPair<int,int>> &expected){
        QVector<QPair<int,int>> actual;QElapsedTimer timer;timer.start();
        while(timer.elapsed()<1000 && actual.size()<expected.size()){
            pollfd p{fd,POLLIN,0};const int ready=::poll(&p,1,50);
            if(ready<0 && errno==EINTR)continue;
            require(ready>=0 && !(p.revents&(POLLERR|POLLHUP|POLLNVAL)),"Virtual input disconnected during capture");
            if(!ready)continue;
            input_event events[32];const auto count=::read(fd,events,sizeof(events));
            if(count<0 && (errno==EAGAIN || errno==EINTR))continue;
            require(count>0 && count%sizeof(input_event)==0,"Invalid virtual event read");
            for(int i=0;i<count/int(sizeof(input_event));++i){
                require(!(events[i].type==EV_SYN && events[i].code==SYN_DROPPED),"Virtual input capture overrun");
                if(events[i].type==EV_KEY)actual.append({events[i].code,events[i].value});
            }
        }
        require(actual==expected,"Kernel event sequence differs from expected output");
    }
    void allReleased(){
        unsigned char state[(KEY_MAX+8)/8]{};
        require(ioctl(fd,EVIOCGKEY(sizeof(state)),state)>=0,"Cannot query virtual key state");
        for(unsigned char byte:state)require(byte==0,"A virtual key remains held after cleanup");
    }
};
}
QJsonObject verifyVirtualInput(){
    // Only event nodes discovered via UI_GET_SYSNAME on our own uinput descriptors are opened.
    std::unique_ptr<Buttons::InputSink> sink;std::unique_ptr<Capture> mouse,keyboard;QJsonArray checks;QString error;
    try {
        sink=std::make_unique<Buttons::InputSink>();
        mouse=std::make_unique<Capture>(*sink,true);keyboard=std::make_unique<Capture>(*sink,false);
        Profile profile;profile.back="Shortcut:Ctrl+C";profile.forward="Volume up";profile.middle="Forward";
        Buttons::Router router(Buttons::mappings(profile),[&](int key,bool down){sink->send(key,down);});
        router.update({0x53});router.releaseAll();keyboard->expect({{KEY_LEFTCTRL,1},{KEY_C,1},{KEY_C,0},{KEY_LEFTCTRL,0}});checks.append("shortcut_kernel_loopback");
        router.update({0x56});router.releaseAll();keyboard->expect({{KEY_VOLUMEUP,1},{KEY_VOLUMEUP,0}});checks.append("media_kernel_loopback");
        router.update({0x52});router.releaseAll();mouse->expect({{BTN_EXTRA,1},{BTN_EXTRA,0}});checks.append("mouse_kernel_loopback");
        router.pulse({KEY_LEFTMETA,KEY_UP});keyboard->expect({{KEY_LEFTMETA,1},{KEY_UP,1},{KEY_UP,0},{KEY_LEFTMETA,0}});checks.append("gesture_pulse_kernel_loopback");
        mouse->allReleased();keyboard->allReleased();checks.append("no_keys_held");
    }catch(const std::exception &e){error=QString::fromUtf8(e.what());}
    // Destroy devices while captures still hold exclusive access, even on a failed write.
    sink.reset();keyboard.reset();mouse.reset();
    return {{"success",error.isEmpty()},{"checks",checks},{"error",error},{"note","Captures only self-created virtual devices; does not test physical Lift presses or GNOME actions"}};
}
