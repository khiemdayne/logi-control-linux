#include "background_service.h"
#include "button_session.h"
#include "button_actions.h"
#include "focus_monitor.h"
#include "app_profiles.h"
#include "device_monitor.h"
#include <QCoreApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QStandardPaths>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonArray>
#include <QTimer>
#include <QSettings>
#include <QFileInfo>
#include <QElapsedTimer>
#include <csignal>
namespace {volatile std::sig_atomic_t stopped=0;void terminateService(int){stopped=1;}}
namespace Background {
QString socketPath(){return QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/lift-control-service.socket";}
QJsonObject deviceJson(const Hidpp::Device &d){
    QJsonArray controls,dpis;for(const auto &c:d.controls)controls.append(QJsonObject{{"cid",c.cid},{"flags",c.flags},{"reporting",c.reporting},{"mappedTo",c.mappedTo}});for(int value:d.supportedDpi)dpis.append(value);
    return {{"path",d.path},{"slot",int(d.slot)},{"unitId",d.unitId},{"name",d.name},{"dpi",d.dpi},{"battery",d.batteryPercent},{"controlsFeature",d.controlsFeature},{"controls",controls},{"dpis",dpis}};
}
Hidpp::Device deviceFromJson(const QJsonObject &j){
    Hidpp::Device d;d.path=j["path"].toString();d.slot=quint8(j["slot"].toInt());d.unitId=j["unitId"].toString();d.name=j["name"].toString();d.dpi=j["dpi"].toInt(-1);d.batteryPercent=j["battery"].toInt(-1);d.controlsFeature=j["controlsFeature"].toInt();
    for(const auto &v:j["controls"].toArray()){auto c=v.toObject();Hidpp::Control control;control.cid=c["cid"].toInt();control.flags=c["flags"].toInt();control.reporting=c["reporting"].toInt();control.mappedTo=c["mappedTo"].toInt();d.controls.append(control);}for(auto v:j["dpis"].toArray())d.supportedDpi.append(v.toInt());return d;
}
QJsonObject request(const QJsonObject &message,int timeout){
    QLocalSocket socket;socket.connectToServer(socketPath());if(!socket.waitForConnected(timeout))return {{"ok",false},{"error",socket.errorString()}};
    socket.write(QJsonDocument(message).toJson(QJsonDocument::Compact)+'\n');if(!socket.waitForBytesWritten(timeout))return {{"ok",false},{"error","Không gửi được lệnh tới dịch vụ"}};
    QElapsedTimer elapsed;elapsed.start();while(!socket.canReadLine() && elapsed.elapsed()<timeout)if(!socket.waitForReadyRead(timeout-int(elapsed.elapsed())))break;
    if(!socket.canReadLine() || socket.bytesAvailable()>65536)return {{"ok",false},{"error","Dịch vụ không phản hồi"}};
    const auto doc=QJsonDocument::fromJson(socket.readLine(65537));if(!doc.isObject())return {{"ok",false},{"error","Phản hồi dịch vụ không hợp lệ"}};return doc.object();
}
bool ensureRunning(QString &error){
    if(request({{"command","status"}},100)["ok"].toBool())return true;
    if(!QProcess::startDetached(QCoreApplication::applicationFilePath(),{"--daemon"})){error="Không khởi động được dịch vụ nền";return false;}
    for(int i=0;i<30;++i){QThread::msleep(50);if(request({{"command","status"}},100)["ok"].toBool())return true;}
    error="Dịch vụ nền chưa sẵn sàng";return false;
}
int run(bool restore,bool noHardware){
    stopped=0;std::signal(SIGINT,terminateService);std::signal(SIGTERM,terminateService);
    QLockFile lock(socketPath()+".lock");lock.setStaleLockTime(0);if(!lock.tryLock())return 0;
    QLocalServer server;QLocalServer::removeServer(socketPath());server.setSocketOptions(QLocalServer::UserAccessOption);if(!server.listen(socketPath()))return 1;
    ButtonSession worker(nullptr,true);Hidpp::Device device;Profile base;bool ready=false,success=true,automatic=false,pending=false;QString message="Dịch vụ nền sẵn sàng";int recovery=0;
    FocusMonitor focus;QTimer debounce;debounce.setSingleShot(true);debounce.setInterval(300);
    const auto launch=[&]{
        if(noHardware)return;
        auto chosen=base;if(automatic){AppProfiles catalog;QString error;if(QFileInfo::exists(AppProfiles::defaultPath()) && !catalog.load(AppProfiles::defaultPath(),error)){message=error;success=false;automatic=false;return;}chosen=catalog.resolve(focus.appId(),base);}
        ready=false;recovery=0;worker.configure(device,chosen,false,automatic);worker.start();
    };
    QObject::connect(&worker,&ButtonSession::ready,&server,[&]{ready=true;recovery=0;message="Gán nút đang chạy trong dịch vụ nền";});
    QObject::connect(&worker,&ButtonSession::recovering,&server,[&](int attempt){ready=false;recovery=attempt;});
    QObject::connect(&worker,&ButtonSession::ended,&server,[&](bool ok){success=ok;if(!ok){automatic=false;pending=false;}});
    QObject::connect(&worker,&ButtonSession::result,&server,[&](const QString &value){message=value;});
    QObject::connect(&worker,&QThread::finished,&server,[&]{ready=false;if(pending && !stopped){pending=false;launch();}});
    QObject::connect(&debounce,&QTimer::timeout,&server,[&]{if(!automatic)return;pending=true;if(worker.isRunning())worker.requestStop();else {pending=false;launch();}});
    QObject::connect(&focus,&FocusMonitor::changed,&server,[&](const QString &){if(automatic)debounce.start();});
    QObject::connect(&focus,&FocusMonitor::availabilityChanged,&server,[&](bool){if(automatic)debounce.start();});
    const auto status=[&]{return QJsonObject{{"ok",true},{"running",worker.isRunning() || pending},{"ready",ready},{"success",success},{"message",message},{"recovery",recovery},{"automatic",automatic},{"device",deviceJson(device)}};};
    QObject::connect(&server,&QLocalServer::newConnection,&server,[&]{while(auto *client=server.nextPendingConnection()){
        client->setReadBufferSize(65537);auto *deadline=new QTimer(client);deadline->setSingleShot(true);QObject::connect(deadline,&QTimer::timeout,client,&QLocalSocket::abort);deadline->start(2000);
        QObject::connect(client,&QLocalSocket::disconnected,client,&QObject::deleteLater);
        QObject::connect(client,&QLocalSocket::readyRead,&server,[&,client]{
            if(client->bytesAvailable()>65536){client->abort();return;}if(!client->canReadLine())return;
            const auto doc=QJsonDocument::fromJson(client->readLine(65537));const auto j=doc.object();const auto command=j["command"].toString();QJsonObject reply;
            if(!doc.isObject())reply={{"ok",false},{"error","Invalid JSON"}};
            else if(command=="status")reply=status();
            else if(command=="stop"){restore=false;automatic=false;pending=false;debounce.stop();worker.requestStop();reply=status();}
            else if(command=="shutdown"){automatic=false;pending=false;stopped=1;worker.requestStop();reply=status();}
            else if(command=="start"){
                Profile next;QString error;const auto target=deviceFromJson(j["device"].toObject());
                if(noHardware)reply={{"ok",false},{"error","Hardware disabled"}};
                else if(worker.isRunning() || pending)reply={{"ok",false},{"error","Dịch vụ đang chạy; dừng phiên cũ trước"}};
                else if(!Profile::fromJson(j["profile"].toObject(),next,error) || !target.isLift() || target.path.isEmpty())reply={{"ok",false},{"error",error.isEmpty()?"Invalid Lift":error}};
                else {restore=false;device=target;base=next;automatic=j["automatic"].toBool();success=true;launch();reply=status();}
            }else reply={{"ok",false},{"error","Unknown command"}};
            client->write(QJsonDocument(reply).toJson(QJsonDocument::Compact)+'\n');client->disconnectFromServer();
        });
    }});
    QTimer termination;QObject::connect(&termination,&QTimer::timeout,&server,[&]{if(stopped){automatic=false;pending=false;worker.requestStop();if(!worker.isRunning())QCoreApplication::quit();}});termination.start(100);
    // Restore is opt-in through the existing login setting. Never load a malformed profile.
    DeviceMonitor monitor(!noHardware);QTimer discovery;DiscoveryBackoff discoveryBackoff;discoveryBackoff.begin();discovery.setSingleShot(true);
    const auto restoreSaved=[&]{if(!restore || noHardware || worker.isRunning() || stopped || !QSettings().value("autoApply",false).toBool())return;QString error;Profile saved;if(!Profile::load(Profile::defaultPath(),saved,error)){message=error;return;}const auto found=Hidpp::probe();QVector<Hidpp::Device> lifts;for(auto d:found.devices)if(d.isLift())lifts.append(d);if(lifts.size()!=1){message="Chờ một Lift kết nối";if(!found.accessDenied && !found.busy){const int delay=discoveryBackoff.nextDelay();if(delay>=0)discovery.start(delay);}return;}discoveryBackoff.connected();device=lifts.first();base=saved;automatic=QSettings().value("perApp",false).toBool();
        if(device.dpi!=base.dpi){const auto applied=Hidpp::applyDpi(device,base.dpi);if(!applied.success){message=applied.error;return;}device.dpi=applied.dpi;}
        if(automatic || !Buttons::mappings(base).isEmpty())launch();};
    QObject::connect(&discovery,&QTimer::timeout,&server,restoreSaved);QObject::connect(&monitor,&DeviceMonitor::topologyChanged,&server,[&](const QString &,const QString &action,bool logitech){if(logitech && action!="remove"){discoveryBackoff.begin();discovery.start(1000);}});QObject::connect(&monitor,&DeviceMonitor::resumed,&server,[&]{discoveryBackoff.begin();discovery.start(1000);});if(restore)discovery.start(0);
    const int code=QCoreApplication::exec();worker.requestStop();worker.wait();server.close();return code;
}
}
