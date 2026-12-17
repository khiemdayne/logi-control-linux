#include "window.h"
#include "background_service.h"
#include "hidpp.h"
#include "button_actions.h"
#include "input_verification.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <iostream>
#include <QApplication>
#include <QTimer>
#include <QScrollArea>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QStandardPaths>
#include <csignal>
namespace { volatile std::sig_atomic_t terminationRequested=0; void requestTermination(int){terminationRequested=1;} }
int main(int argc, char **argv) {
    if(argc>1 && QByteArray(argv[1])=="--daemon"){
        QCoreApplication app(argc,argv);QCoreApplication::setOrganizationName("LiftControl");QCoreApplication::setApplicationName("LiftControl");
        return Background::run(app.arguments().contains("--restore"),app.arguments().contains("--no-hardware"));
    }
    if(argc>1 && QByteArray(argv[1]).startsWith("--service-")){
        QCoreApplication app(argc,argv);QCoreApplication::setOrganizationName("LiftControl");QCoreApplication::setApplicationName("LiftControl");
        const QString option=QString::fromLocal8Bit(argv[1]);QString command=option=="--service-status"?"status":option=="--service-stop"?"stop":option=="--service-shutdown"?"shutdown":"";
        if(command.isEmpty())return 1;const auto reply=Background::request({{"command",command}});std::cout<<QJsonDocument(reply).toJson().constData();return reply["ok"].toBool()?0:1;
    }
    if(argc>1 && QByteArray(argv[1])=="--verify-input"){
        QCoreApplication app(argc,argv);std::signal(SIGINT,requestTermination);std::signal(SIGTERM,requestTermination);
        const auto report=verifyVirtualInput();std::cout<<QJsonDocument(report).toJson().constData();return report.value("success").toBool()?0:3;
    }
    if(argc>1 && QByteArray(argv[1])=="--check-input"){
        QCoreApplication app(argc,argv);const auto error=Buttons::checkInput();
        std::cout<<QJsonDocument(QJsonObject{{"success",error.isEmpty()},{"error",error}}).toJson().constData();return error.isEmpty()?0:1;
    }
    if (argc > 1 && QByteArray(argv[1]) == "--probe") {
        QCoreApplication app(argc, argv);
        const auto result = Hidpp::probe(); QJsonArray devices, diagnostics;
        for (const auto &d : result.devices) { QJsonArray values; for(int value:d.supportedDpi) values.append(value); QJsonArray controls; for(const auto &c:d.controls) controls.append(QJsonObject{{"cid",c.cid},{"task",c.task},{"flags",c.flags},{"group",c.group},{"groupMask",c.groupMask},{"reporting",c.reporting},{"mappedTo",c.mappedTo}}); devices.append(QJsonObject{{"path",d.path},{"unitId",d.unitId},{"slot",d.slot},{"name",d.name},{"protocol",d.protocol},{"batteryPercent",d.batteryPercent},{"batteryLevel",d.batteryLevel},{"dpi",d.dpi},{"supportedDpi",values},{"controlsFeature",d.controlsFeature},{"controls",controls},{"isLift",d.isLift()}}); }
        for (const auto &d : result.diagnostics) diagnostics.append(d);
        std::cout << QJsonDocument(QJsonObject{{"devices",devices},{"diagnostics",diagnostics}}).toJson().constData();
        return result.devices.isEmpty() ? 2 : 0;
    }
    if(argc>1 && QByteArray(argv[1])=="--verify-device"){
        QCoreApplication app(argc,argv);
        std::signal(SIGINT,requestTermination);std::signal(SIGTERM,requestTermination);
        const auto probe=Hidpp::probe();QVector<Hidpp::Device> lifts;
        for(const auto &d:probe.devices)if(d.isLift())lifts.append(d);
        if(lifts.size()!=1){
            QJsonArray diagnostics;for(const auto &line:probe.diagnostics)diagnostics.append(line);
            std::cout<<QJsonDocument(QJsonObject{{"success",false},{"error","Expected one responding Lift; stop remapping and move the mouse, then retry"},{"diagnostics",diagnostics}}).toJson().constData();return 2;
        }
        if(terminationRequested)return 1;
        const auto report=Hidpp::verifyDevice(lifts.first());
        std::cout<<QJsonDocument(report).toJson().constData();return report.value("success").toBool()?0:3;
    }
    if (argc > 1 && QByteArray(argv[1]) == "--set-dpi") {
        QCoreApplication app(argc, argv);
        bool ok=false;const int value=argc==3?QString::fromLocal8Bit(argv[2]).toInt(&ok):0;
        if(!ok || value<400 || value>4000){std::cerr<<"Usage: lift-control --set-dpi <400..4000>\n";return 1;}
        const auto probe=Hidpp::probe();QVector<Hidpp::Device> lifts;
        for(const auto &d:probe.devices)if(d.isLift())lifts.append(d);
        if(lifts.size()!=1){std::cerr<<"Expected exactly one responding Lift; found "<<lifts.size()<<"\n";for(const auto &message:probe.diagnostics)std::cerr<<message.toStdString()<<"\n";for(const auto &d:probe.devices)std::cerr<<"Device: "<<d.name.toStdString()<<"\n";return 2;}
        const auto result=Hidpp::applyDpi(lifts.first(),value);
        std::cout<<QJsonDocument(QJsonObject{{"success",result.success},{"dpi",result.dpi},{"error",result.error}}).toJson().constData();
        return result.success?0:3;
    }
    QApplication app(argc, argv);
    std::signal(SIGINT,requestTermination);std::signal(SIGTERM,requestTermination);
    QCoreApplication::setOrganizationName("LiftControl");
    QCoreApplication::setApplicationName("LiftControl");
    app.setDesktopFileName("lift-control");
    app.setStyle("Fusion");
    const bool testing=app.arguments().contains("--smoke-test") || app.arguments().contains("--screenshot");
    const auto runtime=QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    QLockFile instanceLock(runtime+"/lift-control-ui.lock");instanceLock.setStaleLockTime(0);
    QLocalServer server;const auto socket=runtime+"/lift-control-ui.socket";
    if(!testing){
        if(!instanceLock.tryLock()){
            QLocalSocket client;client.connectToServer(socket);
            if(client.waitForConnected(1000)){client.write("show\n");client.waitForBytesWritten(1000);return 0;}
            std::cerr<<"Lift Control is already running; open it from the system tray.\n";return 1;
        }
        QLocalServer::removeServer(socket);server.setSocketOptions(QLocalServer::UserAccessOption);
        if(!server.listen(socket)){std::cerr<<server.errorString().toStdString()<<"\n";return 1;}
    }
    Window window;
    window.show();
    QObject::connect(&server,&QLocalServer::newConnection,&window,[&server,&window]{
        while(auto *client=server.nextPendingConnection()){
            const auto activate=[client,&window]{
                if(!client->canReadLine())return;
                if(client->readLine(32)=="show\n")window.showFromTray();
                client->disconnectFromServer();
            };
            QObject::connect(client,&QLocalSocket::readyRead,&window,activate);
            QObject::connect(client,&QLocalSocket::disconnected,client,&QObject::deleteLater);
            QTimer::singleShot(2000,client,&QLocalSocket::disconnectFromServer);
            activate();
        }
    });
    if(app.arguments().contains("--background") && !testing)QTimer::singleShot(0,&window,[&window]{window.startBackground();});
    QTimer terminationTimer;
    QObject::connect(&terminationTimer,&QTimer::timeout,&window,[&window]{if(terminationRequested){terminationRequested=0;window.requestExit();}});
    terminationTimer.start(100);
    const int screenshotIndex = app.arguments().indexOf("--screenshot");
    if (screenshotIndex >= 0 && screenshotIndex + 1 < app.arguments().size()) {
        const auto path = app.arguments().at(screenshotIndex + 1);
        QTimer::singleShot(200, &app, [&window, &app, path]{
            auto *scroll=qobject_cast<QScrollArea *>(window.centralWidget());
            QWidget *content=scroll?scroll->widget():&window;
            app.exit(content->grab().save(path) ? 0 : 1);
        });
    }
    if (app.arguments().contains("--smoke-test")) QTimer::singleShot(150, &app, &QApplication::quit);
    return app.exec();
}
