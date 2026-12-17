#include "autostart.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QElapsedTimer>
#include <QDir>
#include <iostream>
#include <stdexcept>
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);QProcess first;
    try {
        QTemporaryDir tmp;check(tmp.isValid(),"temporary directory unavailable");QString error;
        check(Autostart::setEnabled(tmp.path(),"/tmp/My App/lift-control",true,error),"enable autostart failed");
        check(Autostart::enabled(tmp.path()),"autostart not enabled");
        QFile entry(Autostart::entryPath(tmp.path()));check(entry.open(QIODevice::ReadOnly),"desktop entry not written");
        check(entry.readAll().contains("Exec=\"/tmp/My App/lift-control\" --daemon --restore\n"),"space in executable path not quoted");entry.close();
        check(Autostart::desktopEntry("/tmp/100%/lift",true).contains("100%%/lift"),"desktop field code not escaped");
        check(Autostart::desktopEntry("/tmp/$test/lift",true).contains("\\\\$test"),"dollar escaping");
        check(Autostart::setEnabled(tmp.path(),"/tmp/My App/lift-control",false,error) && !Autostart::enabled(tmp.path()),"disable autostart failed");
        check(!Autostart::setEnabled(tmp.path(),"/tmp/invalid\nExec=bad",true,error),"desktop key injection accepted");
        check(!Autostart::setEnabled(tmp.path(),"relative/path",true,error),"relative executable accepted");
        check(argc==2,"binary path missing");
        const auto runtime=tmp.path()+"/runtime";check(QDir().mkpath(runtime),"runtime creation failed");
        QFile::setPermissions(runtime,QFileDevice::ReadOwner|QFileDevice::WriteOwner|QFileDevice::ExeOwner);
        auto env=QProcessEnvironment::systemEnvironment();env.insert("QT_QPA_PLATFORM","offscreen");env.insert("XDG_RUNTIME_DIR",runtime);env.insert("XDG_CONFIG_HOME",tmp.path()+"/config");
        first.setProcessEnvironment(env);first.start(argv[1],{"--no-hardware","--background"});check(first.waitForStarted(2000),"first instance failed to start");
        QElapsedTimer timeout;timeout.start();
        while(!QFileInfo::exists(runtime+"/lift-control-ui.socket") && timeout.elapsed()<3000 && first.state()!=QProcess::NotRunning)first.waitForReadyRead(25);
        check(QFileInfo::exists(runtime+"/lift-control-ui.socket"),"activation socket unavailable");
        QProcess second;second.setProcessEnvironment(env);second.start(argv[1],{"--no-hardware"});check(second.waitForFinished(3000) && second.exitCode()==0,"second instance did not activate first");
        check(first.state()==QProcess::Running,"first instance exited unexpectedly");
        first.terminate();check(first.waitForFinished(3000) && first.exitStatus()==QProcess::NormalExit && first.exitCode()==0,"SIGTERM did not exit cleanly");
        check(!QFileInfo::exists(runtime+"/lift-control-ui.lock"),"instance lock left behind");
    }catch(const std::exception &e){if(first.state()!=QProcess::NotRunning){first.kill();first.waitForFinished(1000);}std::cerr<<e.what()<<'\n'<<first.readAllStandardError().constData();return 1;}
    return 0;
}
