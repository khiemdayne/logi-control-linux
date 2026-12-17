#include "focus_monitor.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QLabel>
#include "window.h"
#include <QDBusConnection>
#include <QElapsedTimer>
#include <QThread>
#include <functional>
#include <iostream>
#include <stdexcept>
class FakeFocus : public QObject {
 Q_OBJECT
 Q_CLASSINFO("D-Bus Interface","org.liftcontrol.Focus")
public:
 QString id="firefox.desktop";
public slots:
 QString GetActiveApp(){return id;}
signals:
 void ActiveAppChanged(const QString &id);
};
static bool until(const std::function<bool()> &condition){QElapsedTimer time;time.start();while(!condition() && time.elapsed()<2500){QCoreApplication::processEvents();QThread::msleep(2);}return condition();}
int main(int argc,char **argv){
 QTemporaryDir temp;if(!temp.isValid())return 1;qputenv("QT_QPA_PLATFORM","offscreen");qputenv("XDG_CONFIG_HOME",temp.path().toUtf8());
 QApplication app(argc,argv);QCoreApplication::setOrganizationName("LiftFocusTest");QCoreApplication::setApplicationName("LiftFocusTest");auto bus=QDBusConnection::sessionBus();FakeFocus fake;
 try {
    if(!bus.registerService("org.liftcontrol.Focus") || !bus.registerObject("/org/liftcontrol/Focus",&fake,QDBusConnection::ExportAllSlots|QDBusConnection::ExportAllSignals))throw std::runtime_error("mock service registration");
    Window window;window.show();auto *label=window.findChild<QLabel *>("focusStatus");if(!label)throw std::runtime_error("focus label missing");
    FocusMonitor monitor;
    if(!until([&]{return monitor.isAvailable() && monitor.appId()=="firefox.desktop";}))throw std::runtime_error("initial app query");
    if(!until([&]{return label->text().contains("firefox.desktop");}))throw std::runtime_error("UI initial app missing");
    emit fake.ActiveAppChanged("org.gnome.Terminal.desktop");
    if(!until([&]{return monitor.appId()=="org.gnome.Terminal.desktop";}))throw std::runtime_error("focus signal");
    emit fake.ActiveAppChanged("../../invalid.desktop");QElapsedTimer settle;settle.start();while(settle.elapsed()<60){QCoreApplication::processEvents();QThread::msleep(1);}
    if(monitor.appId()!="org.gnome.Terminal.desktop")throw std::runtime_error("invalid app ID accepted from D-Bus");
    bus.unregisterService("org.liftcontrol.Focus");
    if(!until([&]{return !monitor.isAvailable() && monitor.appId().isEmpty();}))throw std::runtime_error("lost extension did not clear focus");
    if(!until([&]{return label->text().contains("Chưa kết nối");}))throw std::runtime_error("UI hides extension loss behind default profile");window.close();
 }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
 return 0;
}
#include "focus_tests.moc"
