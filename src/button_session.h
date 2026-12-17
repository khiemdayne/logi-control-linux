#pragma once
#include <QThread>
#include <atomic>
#include "hidpp.h"
#include "profile.h"
class ButtonSession : public QThread {
    Q_OBJECT
    Hidpp::Device device;
    Profile profile;
    bool diagnosticMode=false, routeNative=false, localMode=false, attachOnly=false;
    std::atomic_bool detached{false};
    void runRemote();
    std::atomic_bool stopping{false};
protected:
    void run() override;
public:
    explicit ButtonSession(QObject *parent=nullptr,bool local=false):QThread(parent),localMode(local){}
    ~ButtonSession() override { requestStop();wait(); }
    void configure(const Hidpp::Device &d,const Profile &p,bool diagnostic=false,bool allNative=false){device=d;profile=p;diagnosticMode=diagnostic;routeNative=allNative;stopping=false;detached=false;attachOnly=false;}
    void requestStop(){stopping=true;}
    void detach(){detached=true;}
    void attach(){attachOnly=true;stopping=false;detached=false;start();}
    bool usesService()const;
signals:
    void ready();
    void ended(bool success);
    void diagnosticEvent(const QString &message);
    void recovering(int attempt);
    void connected(const QString &name,int battery,int dpi);
    void result(const QString &message);
};
