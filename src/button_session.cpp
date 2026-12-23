#include "button_session.h"
#include "recovery.h"
#include "background_service.h"
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDateTime>
namespace {
void sessionLog(const QString &message){
    const auto root=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if(root.isEmpty() || !QDir().mkpath(root))return;
    const auto path=root+"/session.log";QFile file(path);
    if(file.size()>256*1024){QFile::remove(path+".old");file.rename(path+".old");file.setFileName(path);}
    if(file.open(QIODevice::WriteOnly|QIODevice::Append))file.write((QDateTime::currentDateTimeUtc().toString(Qt::ISODate)+" "+message+"\n").toUtf8());
}
}

bool ButtonSession::usesService()const{
    const auto args=QCoreApplication::arguments();
    return !localMode && !diagnosticMode && !args.contains("--no-hardware") && !args.contains("--smoke-test") && !args.contains("--screenshot");
}
void ButtonSession::runRemote(){
    QString error;
    if(!attachOnly && !Background::ensureRunning(error)){emit ended(false);emit result(error);return;}
    auto state=Background::request(attachOnly?QJsonObject{{"command","status"}}:QJsonObject{{"command","start"},{"device",Background::deviceJson(device)},{"profile",profile.toJson()},{"automatic",routeNative}});
    bool announced=false;int previousRecovery=0;QString lastRingError;
    while(!detached){
        if(!state["ok"].toBool()){emit ended(false);emit result("Dịch vụ nền: "+state["error"].toString());return;}
        const auto ringError=state["ringError"].toString();if(ringError!=lastRingError){lastRingError=ringError;if(!ringError.isEmpty())emit ringProblem(ringError);}
        if(stopping){
            state=Background::request({{"command","stop"}});
            while(state["ok"].toBool() && state["running"].toBool()){msleep(100);state=Background::request({{"command","status"}});}
            emit ended(state["ok"].toBool() && state["success"].toBool());emit result(state["message"].toString());return;
        }
        if(state["ready"].toBool() && !announced){auto current=Background::deviceFromJson(state["device"].toObject());emit connected(current.name,current.batteryPercent,current.dpi);emit ready();announced=true;}
        const int attempt=state["recovery"].toInt();if(attempt!=previousRecovery){previousRecovery=attempt;if(attempt){announced=false;emit recovering(attempt);}}
        if(!state["running"].toBool()){emit ended(state["success"].toBool());emit result(state["message"].toString());return;}
        for(int i=0;i<5 && !stopping && !detached;++i)msleep(50);
        if(!detached)state=Background::request({{"command","status"}});
    }
}
bool ButtonSession::queuePulse(const QVector<int> &keys){return !stopping && isRunning() && pulses.enqueue(keys);}
void ButtonSession::run(){
    if(usesService()){runRemote();return;}
    Recovery::Hooks hooks;
    hooks.run=[this](const Hidpp::Device &d){
        pulses.end();
        std::function<void(const QString &)> observer;
        if(diagnosticMode)observer=[this](const QString &event){emit diagnosticEvent(event);};
        sessionLog("Starting button session");
        const auto result=Hidpp::runButtons(d,profile,stopping,[this,d]{if(!stopping)pulses.begin();emit connected(d.name,d.batteryPercent,d.dpi);emit ready();},observer,routeNative,[this]{emit ringRequested();},[this]{return pulses.take();});
        pulses.end();
        sessionLog(QString("Session ended activeMs=%1 reconnectable=%2 restored=%3 error=%4").arg(result.activeMs).arg(result.reconnectable).arg(result.restoreComplete).arg(result.error));
        return result;
    };
    if(diagnosticMode){
        const auto result=hooks.run(device);
        emit ended(result.error.isEmpty());
        emit this->result(result.error.isEmpty()?"Đã dừng kiểm tra và khôi phục nút.":"Kiểm tra đã dừng: "+result.error);return;
    }
    hooks.probe=[]{const auto probe=Hidpp::probe();sessionLog(QString("Recovery probe devices=%1 denied=%2 busy=%3 diagnostics=%4").arg(probe.devices.size()).arg(probe.accessDenied).arg(probe.busy).arg(probe.diagnostics.join("; ")));return probe;};
    hooks.applyDpi=Hidpp::applyDpi;
    hooks.wait=[this](int ms){for(int elapsed=0;elapsed<ms && !stopping;elapsed+=50)msleep(50);return !stopping;};
    hooks.waiting=[this](int attempt){sessionLog(QString("Recovery attempt %1").arg(attempt));emit recovering(attempt);};
    const auto error=Recovery::supervise(device,profile,stopping,hooks);
    emit ended(error.isEmpty());
    emit result(error.isEmpty()?"Đã dừng gán nút và khôi phục các nút đã xử lý.":"Gán nút đã dừng: "+error);
}
