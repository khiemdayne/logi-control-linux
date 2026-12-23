#include "background_service.h"
#include "button_session.h"
#include "button_actions.h"
#include "focus_monitor.h"
#include "app_profiles.h"
#include "device_monitor.h"
#include "ring_actions.h"
#include <QUuid>
#include <QJsonArray>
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
#include <QDir>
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
    const auto existing=request({{"command","status"}},100);
    if(existing["ok"].toBool()){
        if(existing["api"].toInt()>=3)return true;
        if(existing["running"].toBool()){error="Dịch vụ phiên bản cũ đang gán nút. Bấm Dừng rồi bật lại để cập nhật dịch vụ.";return false;}
        const auto shutdown=request({{"command","shutdown"}});
        if(!shutdown["ok"].toBool()){error="Không đóng được dịch vụ phiên bản cũ";return false;}
        for(int i=0;i<30 && request({{"command","status"}},100)["ok"].toBool();++i)QThread::msleep(50);
    }
    if(!QProcess::startDetached(QCoreApplication::applicationFilePath(),{"--daemon"})){error="Không khởi động được dịch vụ nền";return false;}
    for(int i=0;i<30;++i){QThread::msleep(50);if(request({{"command","status"}},100)["api"].toInt()>=3)return true;}
    error="Dịch vụ nền chưa sẵn sàng";return false;
}
int run(bool restore,bool noHardware){
    stopped=0;std::signal(SIGINT,terminateService);std::signal(SIGTERM,terminateService);
    QLockFile lock(socketPath()+".lock");lock.setStaleLockTime(0);if(!lock.tryLock())return 0;
    QLocalServer server;QLocalServer::removeServer(socketPath());server.setSocketOptions(QLocalServer::UserAccessOption);if(!server.listen(socketPath()))return 1;
    ButtonSession worker(nullptr,true);QProcess ringProcess;QString ringToken,ringError;bool ringCancelled=false;Profile activeProfile;Hidpp::Device device;Profile base;bool ready=false,success=true,automatic=false,pending=false;QString message="Dịch vụ nền sẵn sàng";int recovery=0;
    FocusMonitor focus;QTimer debounce;debounce.setSingleShot(true);debounce.setInterval(300);
    const auto launch=[&]{
        if(noHardware)return;
        auto chosen=base;if(automatic){AppProfiles catalog;QString error;if(QFileInfo::exists(AppProfiles::defaultPath(base.model)) && !catalog.load(AppProfiles::defaultPath(base.model),error)){message=error;success=false;automatic=false;return;}chosen=catalog.resolve(focus.appId(),base);if(chosen.model!=base.model){message="Profile ứng dụng thuộc mẫu chuột khác";success=false;automatic=false;return;}}
        activeProfile=chosen;ringToken.clear();ringError.clear();ready=false;recovery=0;worker.configure(device,chosen,false,automatic);worker.start();
    };
    QObject::connect(&worker,&ButtonSession::ringRequested,&server,[&]{
        if(!ready || !worker.isRunning() || stopped || activeProfile.extraButtons.value(0x1a0)!="Actions Ring")return;
        if(ringProcess.state()!=QProcess::NotRunning){ringToken.clear();ringCancelled=true;ringProcess.terminate();return;}
        ringError.clear();ringCancelled=false;ringToken=QUuid::createUuid().toString(QUuid::WithoutBraces);
        QJsonArray items;for(const auto &item:activeProfile.ringActions)items.append(item);
        ringProcess.setProgram(QCoreApplication::applicationFilePath());ringProcess.setArguments({"--actions-ring","--token",ringToken,"--items",QString::fromUtf8(QJsonDocument(items).toJson(QJsonDocument::Compact))});ringProcess.start();
    });
    QObject::connect(&ringProcess,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),&server,[&](int code,QProcess::ExitStatus){ringToken.clear();if(code!=0 && !ringCancelled)ringError="Actions Ring chưa hiển thị được: "+QString::fromLocal8Bit(ringProcess.readAllStandardError().left(2048));});
    QObject::connect(&ringProcess,&QProcess::errorOccurred,&server,[&](QProcess::ProcessError){if(ringCancelled)return;ringToken.clear();ringError="Không mở được Actions Ring: "+ringProcess.errorString();});
    QObject::connect(&worker,&QThread::finished,&server,[&]{ringToken.clear();ringCancelled=true;if(ringProcess.state()!=QProcess::NotRunning)ringProcess.terminate();});
    QObject::connect(&worker,&ButtonSession::ready,&server,[&]{ready=true;recovery=0;message="Gán nút đang chạy trong dịch vụ nền";});
    QObject::connect(&worker,&ButtonSession::recovering,&server,[&](int attempt){ringToken.clear();ringCancelled=true;if(ringProcess.state()!=QProcess::NotRunning)ringProcess.terminate();ready=false;recovery=attempt;});
    QObject::connect(&worker,&ButtonSession::ended,&server,[&](bool ok){success=ok;if(!ok){automatic=false;pending=false;}});
    QObject::connect(&worker,&ButtonSession::result,&server,[&](const QString &value){message=value;});
    QObject::connect(&worker,&QThread::finished,&server,[&]{ready=false;if(pending && !stopped){pending=false;launch();}});
    QObject::connect(&debounce,&QTimer::timeout,&server,[&]{if(!automatic)return;ready=false;ringToken.clear();ringCancelled=true;if(ringProcess.state()!=QProcess::NotRunning)ringProcess.terminate();pending=true;if(worker.isRunning())worker.requestStop();else {pending=false;launch();}});
    QObject::connect(&focus,&FocusMonitor::changed,&server,[&](const QString &){if(automatic)debounce.start();});
    QObject::connect(&focus,&FocusMonitor::availabilityChanged,&server,[&](bool){if(automatic)debounce.start();});
    const auto status=[&]{return QJsonObject{{"ringError",ringError},{"api",3},{"ok",true},{"running",worker.isRunning() || pending},{"ready",ready},{"success",success},{"message",message},{"recovery",recovery},{"automatic",automatic},{"device",deviceJson(device)}};};
    QObject::connect(&server,&QLocalServer::newConnection,&server,[&]{while(auto *client=server.nextPendingConnection()){
        client->setReadBufferSize(65537);auto *deadline=new QTimer(client);deadline->setSingleShot(true);QObject::connect(deadline,&QTimer::timeout,client,&QLocalSocket::abort);deadline->start(2000);
        QObject::connect(client,&QLocalSocket::disconnected,client,&QObject::deleteLater);
        QObject::connect(client,&QLocalSocket::readyRead,&server,[&,client]{
            if(client->bytesAvailable()>65536){client->abort();return;}if(!client->canReadLine())return;
            const auto doc=QJsonDocument::fromJson(client->readLine(65537));const auto j=doc.object();const auto command=j["command"].toString();QJsonObject reply;
            if(!doc.isObject())reply={{"ok",false},{"error","Invalid JSON"}};
            else if(command=="status")reply=status();
            else if(command=="ring-select"){
                const double index=j["index"].toDouble(-1);
                if(ringToken.isEmpty() || j["token"].toString()!=ringToken || !worker.isRunning() || !ready || stopped)reply={{"ok",false},{"error","Actions Ring đã hết hiệu lực; hãy mở lại bằng nút Haptic"}};
                else if(index<0 || index>=8 || index!=int(index))reply={{"ok",false},{"error","Ô Actions Ring không hợp lệ"}};
                else {ringToken.clear();const auto action=activeProfile.ringActions.value(int(index));bool accepted=true;
                    if(action=="Files")accepted=QProcess::startDetached("xdg-open",{QDir::homePath()});
                    else if(action!="Disabled")accepted=worker.queuePulse(Ring::keys(action));
                    reply={{"ok",accepted},{"error",accepted?QString():QString("Chưa chạy được hành động; kiểm tra phiên gán nút rồi thử lại")}};
                }
            }
            else if(command=="stop"){ringToken.clear();ringCancelled=true;if(ringProcess.state()!=QProcess::NotRunning)ringProcess.terminate();restore=false;automatic=false;pending=false;debounce.stop();worker.requestStop();reply=status();}
            else if(command=="shutdown"){automatic=false;pending=false;stopped=1;worker.requestStop();reply=status();}
            else if(command=="start"){
                Profile next;QString error;const auto target=deviceFromJson(j["device"].toObject());
                if(noHardware)reply={{"ok",false},{"error","Hardware disabled"}};
                else if(worker.isRunning() || pending)reply={{"ok",false},{"error","Dịch vụ đang chạy; dừng phiên cũ trước"}};
                else if(!Profile::fromJson(j["profile"].toObject(),next,error) || !target.isSupported() || target.path.isEmpty() || next.model!=target.model())reply={{"ok",false},{"error",error.isEmpty()?"Invalid Lift":error}};
                else {restore=false;device=target;base=next;automatic=j["automatic"].toBool();success=true;launch();reply=status();}
            }else reply={{"ok",false},{"error","Unknown command"}};
            client->write(QJsonDocument(reply).toJson(QJsonDocument::Compact)+'\n');client->disconnectFromServer();
        });
    }});
    QTimer termination;QObject::connect(&termination,&QTimer::timeout,&server,[&]{if(stopped){automatic=false;pending=false;worker.requestStop();if(!worker.isRunning())QCoreApplication::quit();}});termination.start(100);
    // Restore is opt-in through the existing login setting. Never load a malformed profile.
    DeviceMonitor monitor(!noHardware);QTimer discovery;DiscoveryBackoff discoveryBackoff;discoveryBackoff.begin();discovery.setSingleShot(true);
    const auto restoreSaved=[&]{if(!restore || noHardware || worker.isRunning() || stopped || !QSettings().value("autoApply",false).toBool())return;QString error;Profile saved;const auto model=QSettings().value("selectedModel","lift").toString();if(!Profile::load(Profile::defaultPath(model),saved,error) || saved.model!=model){message=error;return;}const auto found=Hidpp::probe();QVector<Hidpp::Device> lifts;for(auto d:found.devices)if(d.isSupported() && d.model()==model)lifts.append(d);if(lifts.size()!=1){message="Chờ chuột đã chọn kết nối";if(!found.accessDenied && !found.busy){const int delay=discoveryBackoff.nextDelay();if(delay>=0)discovery.start(delay);}return;}discoveryBackoff.connected();device=lifts.first();base=saved;automatic=QSettings().value("perApp",false).toBool();
        if(device.dpi!=base.dpi){const auto applied=Hidpp::applyDpi(device,base.dpi);if(!applied.success){message=applied.error;return;}device.dpi=applied.dpi;}
        if(automatic || !Buttons::mappings(base).isEmpty())launch();};
    QObject::connect(&discovery,&QTimer::timeout,&server,restoreSaved);QObject::connect(&monitor,&DeviceMonitor::topologyChanged,&server,[&](const QString &,const QString &action,bool logitech){if(logitech && action!="remove"){discoveryBackoff.begin();discovery.start(1000);}});QObject::connect(&monitor,&DeviceMonitor::resumed,&server,[&]{discoveryBackoff.begin();discovery.start(1000);});if(restore)discovery.start(0);
    const int code=QCoreApplication::exec();ringToken.clear();if(ringProcess.state()!=QProcess::NotRunning){ringProcess.terminate();if(!ringProcess.waitForFinished(1500)){ringProcess.kill();ringProcess.waitForFinished(500);}}worker.requestStop();worker.wait();server.close();return code;
}
}
