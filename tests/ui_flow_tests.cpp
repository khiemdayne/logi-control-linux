#include "window.h"
#include "profile.h"
#include "app_profiles.h"
#include "theme_switch.h"
#include <QTimer>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QDialog>
#include <QTemporaryDir>
#include <QSlider>
#include <QPalette>
#include <stdexcept>
#include <iostream>
class WindowTestAccess {
public:
    static void quietDiscovery(Window &window){window.probing=true;window.quietProbe=true;window.updateControls();}
    static void complete(Window &window,const Hidpp::ProbeResult &result){window.completeDiscovery(result,true);}
    static void pendingSwitch(Window &window,bool probing){window.quietProbe=false;window.autoSwitchArmed=true;window.switchPending=true;window.probing=probing;window.updateControls();}
    static void probeFinished(Window &window){window.probing=false;window.updateControls();}
    static void armEditor(Window &window){
        window.autoSwitchArmed=true;window.switchPending=false;window.probing=false;
        window.selected.name="Lift";window.selected.unitId="original-unit";window.selected.path="/dev/hidraw99";window.selected.slot=2;window.selected.controlsFeature=9;window.selected.dpi=1000;
        for(int cid:{0x52,0x53,0x56,0xfd}){Hidpp::Control c;c.cid=cid;c.flags=0x130;window.selected.controls.append(c);}
        window.updateControls();
    }
    static void finishDifferentDevice(Window &window){window.selected.unitId="different-unit";window.probing=false;window.finishLiveApply();}
    static bool pending(const Window &window){return window.liveApplyPending;}
    static QString stagedBack(const Window &window){return window.liveApplyProfile.back;}
    static void finishWithoutDevice(Window &window){window.selected=Hidpp::Device{};window.probing=false;window.finishLiveApply();}
    static bool armed(const Window &window){return window.autoSwitchArmed || window.switchPending;}
};
template<class T>T *child(Window &w,const char *name){auto *value=w.findChild<T *>(name);if(!value)throw std::runtime_error(name);return value;}
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
    QTemporaryDir temp;if(!temp.isValid())return 1;
    qputenv("XDG_CONFIG_HOME",temp.path().toUtf8());qputenv("QT_QPA_PLATFORM","offscreen");
    QApplication app(argc,argv);QCoreApplication::setOrganizationName("LiftControlUITest");QCoreApplication::setApplicationName("LiftControlUITest");
    try {
        DiscoveryBackoff retries;check(retries.nextDelay()==-1,"inactive discovery retried");retries.begin();for(int expected:{1000,2000,4000,8000,16000,30000})check(retries.nextDelay()==expected,"discovery backoff wrong");check(retries.nextDelay()==-1,"discovery retries unbounded");retries.begin();retries.connected();check(retries.nextDelay()==-1,"connected discovery still retries");
        DeviceMonitor disabled(false);check(!disabled.isAvailable(),"disabled monitor opened hardware");
        AppProfiles initial;Profile browser;browser.back="Shortcut:Ctrl+L";initial.profiles.insert("firefox.desktop",browser);QString setupError;if(!initial.save(AppProfiles::defaultPath(),setupError))throw std::runtime_error("catalog fixture save");
        {
            Window window;window.show();app.processEvents();
            check(!window.findChild<QPushButton *>("applyChanges") && child<QPushButton>(window,"saveProfile")->text()=="Lưu và áp dụng","duplicate save/apply controls");
            auto *theme=child<ThemeSwitch>(window,"themeChoice");check(!theme->isChecked() && qApp->palette().color(QPalette::Window)==QColor("#f4f6f8"),"default theme is not light");
            theme->click();check(qApp->palette().color(QPalette::Window)==QColor("#151922"),"dark palette not applied");
            child<QPushButton>(window,"testMouse")->click();app.processEvents();
            auto *diagnostic=child<QCheckBox>(window,"diagnosticMode");auto *log=child<QPlainTextEdit>(window,"diagnosticLog");auto *toggle=child<QPushButton>(window,"buttonToggle");
            check(!diagnostic->isChecked() && !log->isVisible() && !toggle->isEnabled(),"unsafe diagnostic defaults");
            diagnostic->click();app.processEvents();check(log->isVisible() && toggle->text()=="Bắt đầu kiểm tra" && !toggle->isEnabled(),"diagnostic UI enabled hardware without a device");
            auto *action=child<QComboBox>(window,"backAction");auto *shortcut=child<QLineEdit>(window,"backShortcut");
            WindowTestAccess::quietDiscovery(window);check(action->isEnabled(),"quiet discovery locks editor");
            Hidpp::ProbeResult empty;WindowTestAccess::complete(window,empty);
            WindowTestAccess::pendingSwitch(window,true);
            check(toggle->isEnabled() && !action->isEnabled(),"pending switch cannot be cancelled");
            toggle->click();check(!WindowTestAccess::armed(window),"stop left queued auto switch armed");
            WindowTestAccess::probeFinished(window);check(action->isEnabled() && child<QPushButton>(window,"saveProfile")->isEnabled(),"cancel during probe left editor locked");
            auto *perApp=child<QCheckBox>(window,"perApp");perApp->setChecked(true);WindowTestAccess::pendingSwitch(window,false);
            perApp->click();check(!WindowTestAccess::armed(window) && action->isEnabled(),"turning off auto profiles left editor locked");
            auto *top=child<QComboBox>(window,"topAction");auto *topShortcut=child<QLineEdit>(window,"topShortcut");
            check(top->currentText()=="Native DPI","DPI button default changed");top->setCurrentText("Keyboard shortcut");topShortcut->setText("Alt+Tab");
            action->setCurrentText("Keyboard shortcut");shortcut->setText("Ctrl+C");
            child<QPushButton>(window,"saveProfile")->click();
            Profile saved;QString error;check(Profile::load(Profile::defaultPath(),saved,error) && saved.back=="Shortcut:Ctrl+C" && saved.top=="Shortcut:Alt+Tab" && !saved.gestures,"UI save lost shortcut");
            auto *scope=child<QComboBox>(window,"profileScope");scope->setCurrentIndex(scope->findData("firefox.desktop"));
            check(shortcut->text()=="Ctrl+L","app profile not loaded into editor");shortcut->setText("Ctrl+V");child<QPushButton>(window,"saveProfile")->click();
            AppProfiles catalog;check(catalog.load(AppProfiles::defaultPath(),error) && catalog.profiles["firefox.desktop"].back=="Shortcut:Ctrl+V","app UI save failed");
            check(Profile::load(Profile::defaultPath(),saved,error) && saved.back=="Shortcut:Ctrl+C","app save overwrote default profile");scope->setCurrentIndex(0);
            WindowTestAccess::armEditor(window);
            Hidpp::ProbeResult found;Hidpp::Device lift;lift.name="LIFT VERTICAL ERGONOMIC MOUSE";lift.path="/dev/hidraw99";found.devices.append(lift);WindowTestAccess::complete(window,found);check(!child<QTimer>(window,"discoveryTimer")->isActive(),"connected device still schedules scans");WindowTestAccess::armEditor(window);
            for(const auto *name:{"backAction","forwardAction","middleAction","topAction"})check(child<QComboBox>(window,name)->isEnabled(),"button editor locked while remapping active");
            action->setCurrentText("Volume up");top->setCurrentText("Disabled");
            auto *applyLive=child<QPushButton>(window,"saveProfile");check(applyLive->isEnabled(),"live apply unavailable");applyLive->click();
            check(WindowTestAccess::pending(window) && WindowTestAccess::stagedBack(window)=="Volume up" && !action->isEnabled(),"live apply did not snapshot form or serialize transition");
            toggle->click();check(!WindowTestAccess::pending(window) && action->isEnabled(),"cannot cancel queued live apply");
            check(Profile::load(Profile::defaultPath(),saved,error) && saved.back=="Shortcut:Ctrl+C","cancelled live apply changed saved profile");
            WindowTestAccess::armEditor(window);applyLive->click();WindowTestAccess::finishWithoutDevice(window);
            check(!WindowTestAccess::pending(window) && action->isEnabled() && Profile::load(Profile::defaultPath(),saved,error) && saved.back=="Shortcut:Ctrl+C","failed live apply left UI locked or overwrote config");
            WindowTestAccess::armEditor(window);applyLive->click();WindowTestAccess::finishDifferentDevice(window);
            check(!WindowTestAccess::pending(window) && Profile::load(Profile::defaultPath(),saved,error) && saved.back=="Shortcut:Ctrl+C","live apply wrote profile after target identity changed");
            child<QPushButton>(window,"testInput")->click();app.processEvents();
            auto *testDialog=window.findChild<QDialog *>("inputTestDialog");check(testDialog && testDialog->findChild<QLineEdit *>("inputTestField"),"input test dialog unavailable");testDialog->close();app.processEvents();
            window.close();app.processEvents();
        }
        {
            Window reopened;reopened.show();app.processEvents();
            check(child<QComboBox>(reopened,"topAction")->currentText()=="Keyboard shortcut" && child<QLineEdit>(reopened,"topShortcut")->text()=="Alt+Tab","DPI button shortcut not restored");
            check(child<ThemeSwitch>(reopened,"themeChoice")->isChecked(),"theme choice not persisted");
            check(!child<QCheckBox>(reopened,"diagnosticMode")->isChecked(),"diagnostic mode persisted across launches");
            check(child<QComboBox>(reopened,"backAction")->currentText()=="Keyboard shortcut" && child<QLineEdit>(reopened,"backShortcut")->text()=="Ctrl+C","saved shortcut not restored in UI");
            reopened.close();app.processEvents();
        }
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
