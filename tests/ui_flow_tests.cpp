#include "window.h"
#include "profile.h"
#include "app_profiles.h"
#include "theme_switch.h"
#include "button_session.h"
#include <QLabel>
#include <QTimer>
#include <QStackedWidget>
#include <QToolButton>
#include <QAbstractItemView>
#include <QScrollArea>
#include <QDir>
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
    static bool transitionNotice(Window &window){window.liveApplyPending=true;window.buttonSession->ended(true);window.status->setText("Đang áp dụng thay đổi…");window.buttonSession->result("Đã dừng gán nút và khôi phục nút.");const bool preserved=window.status->text()=="Đang áp dụng thay đổi…";window.liveApplyPending=false;return preserved;}
    static void sessionFailure(Window &window){window.diagnosticMode->setChecked(false);window.sessionConfigSaved=true;window.buttonSession->ended(false);window.buttonSession->result("Gán nút đã dừng: Button is managed by another configuration; restore it first");}
    static void unsavedFailure(Window &window){window.showFailure("restore button 196: HID++ timeout",UserNotice::Operation::Buttons,false,true);}
    static QString rawFailure(const Window &window){return window.lastFailure.details;}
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
            check(child<QStackedWidget>(window,"settingsPages")->currentIndex()==0,"default page not button editor");
            child<QPushButton>(window,"nav1")->click();check(child<QStackedWidget>(window,"settingsPages")->currentIndex()==1,"DPI navigation failed");child<QPushButton>(window,"nav0")->click();
            check(child<QWidget>(window,"mousePreview")->property("realPhoto").toBool(),"embedded Lift photo unavailable");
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
            child<QPushButton>(window,"nav0")->click();
            child<QToolButton>(window,"mouseLabel_83")->click();app.processEvents();auto *editor=child<QDialog>(window,"actionEditor");check(editor->isVisible() && action->isVisible() && !child<QComboBox>(window,"forwardAction")->isVisible(),"callout did not open only matching action");editor->hide();
            auto *top=child<QComboBox>(window,"topAction");auto *topShortcut=child<QLineEdit>(window,"topShortcut");
            check(top->currentText()=="Native DPI","DPI button default changed");top->setCurrentText("Keyboard shortcut");topShortcut->setText("Alt+Tab");
            action->setCurrentText("Keyboard shortcut");shortcut->setText("Ctrl+C");check(child<QToolButton>(window,"mouseLabel_83")->text()=="Ctrl+C","callout lost assigned shortcut");
            child<QToolButton>(window,"mousePin_83")->click();app.processEvents();child<QPushButton>(window,"editorSave")->click();check(!editor->isVisible(),"editor save did not finish");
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
            check(WindowTestAccess::transitionNotice(window),"old session stop message overwrote applying state");
            WindowTestAccess::sessionFailure(window);app.processEvents();auto *notice=child<QLabel>(window,"statusMessage");
            check(notice->text().contains("Nút chưa sẵn sàng để gán lại") && notice->text().contains("Cấu hình này đã được lưu") && notice->text().contains("Chi tiết kỹ thuật") && !notice->text().contains("Button is managed"),"session failure not translated with saved state");
            check(WindowTestAccess::rawFailure(window).contains("Button is managed"),"raw technical error lost");
            WindowTestAccess::unsavedFailure(window);check(notice->text().contains("Thay đổi lần này chưa được lưu") && notice->text().contains("Tắt rồi bật"),"failed live apply claims changes saved");
            const auto errorPreview=qEnvironmentVariable("LOGI_UI_PREVIEW_DIR");if(!errorPreview.isEmpty()){QDir().mkpath(errorPreview);app.processEvents();auto *scroll=qobject_cast<QScrollArea *>(window.centralWidget());check(scroll->widget()->grab().save(errorPreview+"/failure-message.png"),"error preview failed");}
            window.close();app.processEvents();
        }
        {
            Window reopened;reopened.show();app.processEvents();
            check(child<QComboBox>(reopened,"topAction")->currentText()=="Keyboard shortcut" && child<QLineEdit>(reopened,"topShortcut")->text()=="Alt+Tab","DPI button shortcut not restored");
            check(child<ThemeSwitch>(reopened,"themeChoice")->isChecked(),"theme choice not persisted");
            check(!child<QCheckBox>(reopened,"diagnosticMode")->isChecked(),"diagnostic mode persisted across launches");
            check(child<QComboBox>(reopened,"backAction")->currentText()=="Keyboard shortcut" && child<QLineEdit>(reopened,"backShortcut")->text()=="Ctrl+C","saved shortcut not restored in UI");
            auto *selector=child<QComboBox>(reopened,"deviceChoice");selector->setCurrentIndex(selector->findData("mx-master-4"));app.processEvents();
            check(child<QWidget>(reopened,"mousePreview")->property("realPhoto").toBool() && child<QWidget>(reopened,"mousePreview")->property("photoModel").toString()=="mx-master-4","MX photo missing or wrong image selected");
            check(child<QToolButton>(reopened,"mousePin_83")->geometry().center().y()>child<QToolButton>(reopened,"mousePin_86")->geometry().center().y(),"MX Back/Forward anchors reversed");
            auto *mxDpi=reopened.findChild<QSlider *>();check(mxDpi && mxDpi->minimum()==200 && mxDpi->maximum()==8000,"MX DPI range truncated");
            check(!child<QToolButton>(reopened,"mouseLabel_253")->isVisible() && child<QToolButton>(reopened,"mouseLabel_195")->isVisible(),"wrong model button UI");
            auto *extra=child<QComboBox>(reopened,"extraAction_195");extra->setCurrentText("Keyboard shortcut");child<QLineEdit>(reopened,"extraShortcut_195")->setText("Win");mxDpi->setValue(250);
            child<QPushButton>(reopened,"saveProfile")->click();Profile mxSaved;QString mxError;
            check(Profile::load(Profile::defaultPath("mx-master-4"),mxSaved,mxError) && mxSaved.model=="mx-master-4" && mxSaved.dpi==250 && mxSaved.extraButtons.value(0xc3)=="Shortcut:Win","MX UI save lost model/buttons/DPI");
            selector->setCurrentIndex(selector->findData("lift"));app.processEvents();
            check(child<QToolButton>(reopened,"mouseLabel_253")->isVisible() && child<QToolButton>(reopened,"mouseLabel_253")->text()=="Alt+Tab" && child<QLineEdit>(reopened,"topShortcut")->text()=="Alt+Tab","switching to MX overwrote Lift editor");
            selector->setCurrentIndex(selector->findData("mx-master-4"));app.processEvents();check(child<QLineEdit>(reopened,"extraShortcut_195")->text()=="Win","MX config not reloaded");
            auto *haptic=child<QComboBox>(reopened,"extraAction_416");haptic->setCurrentText("Actions Ring");child<QToolButton>(reopened,"mouseLabel_416")->click();app.processEvents();check(child<QWidget>(reopened,"ringSettings")->isVisible(),"Haptic ring editor unavailable");
            auto *slot=child<QComboBox>(reopened,"ringChoice_0");slot->setCurrentIndex(slot->findData("Keyboard shortcut"));child<QLineEdit>(reopened,"ringShortcut_0")->setText("Ctrl+L");child<QPushButton>(reopened,"editorSave")->click();
            check(Profile::load(Profile::defaultPath("mx-master-4"),mxSaved,mxError) && mxSaved.extraButtons.value(0x1a0)=="Actions Ring" && mxSaved.ringActions[0]=="Shortcut:Ctrl+L","ring UI changes not saved");
            selector->setCurrentIndex(selector->findData("lift"));selector->setCurrentIndex(selector->findData("mx-master-4"));check(haptic->currentText()=="Actions Ring" && child<QLineEdit>(reopened,"ringShortcut_0")->text()=="Ctrl+L","ring editor did not restore saved slots");
            const auto preview=qEnvironmentVariable("LOGI_UI_PREVIEW_DIR");if(!preview.isEmpty()){
                QDir().mkpath(preview);
                child<QToolButton>(reopened,"mouseLabel_416")->click();app.processEvents();check(child<QDialog>(reopened,"actionEditor")->grab().save(preview+"/ring-settings.png"),"ring settings preview failed");child<QDialog>(reopened,"actionEditor")->hide();
                child<QToolButton>(reopened,"mouseLabel_195")->click();app.processEvents();check(child<QDialog>(reopened,"actionEditor")->grab().save(preview+"/action-editor.png"),"editor preview failed");child<QDialog>(reopened,"actionEditor")->hide();
                for(int index=0;index<4;++index){child<QPushButton>(reopened,qPrintable(QString("nav%1").arg(index)))->click();app.processEvents();auto *scroll=qobject_cast<QScrollArea *>(reopened.centralWidget());check(scroll->widget()->grab().save(preview+QString("/mx-dark-%1.png").arg(index)),"preview save failed");}
            }
            reopened.close();app.processEvents();
        }
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
