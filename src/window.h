#pragma once
#include <QMainWindow>
#include "profile.h"
#include "hidpp.h"
#include "app_profiles.h"
#include "device_monitor.h"
class QSlider;
class QComboBox;
class QLabel;
class QPushButton;
class QCloseEvent;
class ButtonSession;
class QSystemTrayIcon;
class QCheckBox;
class QLineEdit;
class QSpinBox;
class QPlainTextEdit;
class FocusMonitor;
class QTimer;
class ThemeSwitch;
class Window : public QMainWindow {
    friend class WindowTestAccess;
public:
    Window();
    void requestExit();
    void showFromTray();
    void startBackground();
private:
    Profile profile;
    AppProfiles appProfiles;
    QComboBox *profileScope;
    QCheckBox *perApp;
    QLabel *focusStatus;
    FocusMonitor *focusMonitor;
    QTimer *switchTimer;
    QString lastExternalApp, pendingAppId, activeAppId;
    Profile sessionBase;
    bool autoSwitchArmed=false, switchPending=false;
    void reloadProfileScopes(const QString &selectedId={});
    void saveEditorProfile();
    void requestProfileSwitch();
    void applyPendingProfile();
    void installFocusExtension();
    void startSavedProfile();
    void updateControls();
    void stopAutoSwitch();
    void applyLiveChanges();
    void finishLiveApply();
    bool persistProfile(const Profile &next,const QString &scope,QString &error);
    bool liveApplyPending=false, liveApplyAuto=false;
    Profile liveApplyProfile;
    QString liveApplyScope, liveApplyUnitId;
    QSlider *dpi;
    QComboBox *back, *forward, *middle, *top;
    QLineEdit *backShortcut, *forwardShortcut, *middleShortcut, *topShortcut;
    QCheckBox *gestureEnabled, *diagnosticMode;
    QPlainTextEdit *diagnosticLog;
    QWidget *gesturePanel;
    QComboBox *gestureButton;
    QSpinBox *gestureThreshold;
    QLineEdit *gestureUp, *gestureDown, *gestureLeft, *gestureRight;
    bool readForm(Profile &next,QString &error) const;
    QLabel *status, *devices;
    void populate(const Profile &values);
    void refresh(bool quiet=false);
    void completeDiscovery(const Hidpp::ProbeResult &result,bool quiet);
    void scheduleDiscovery();
    QTimer *discoveryTimer;
    DeviceMonitor *deviceMonitor;
    DiscoveryBackoff discoveryBackoff;
    bool quietProbe=false;
    QPushButton *scan, *apply, *buttonToggle, *removeApp;
    QPushButton *saveButton, *resetButton, *addAppButton;
    ThemeSwitch *themeChoice;
    ButtonSession *buttonSession;
    void toggleButtons();
    Hidpp::Device selected;
    void applySelectedDpi();
    bool probing = false;
    bool quitting=false, closePending=false, startupAttempted=false, savedProfileValid=false;
    Profile startupProfile;
    QSystemTrayIcon *tray;
    QCheckBox *autoApply, *closeToTray;
    void maybeApplySaved();
    void startButtons(const Profile &next);
    void applyDpiValue(int requested,bool startSavedButtons);
    void closeEvent(QCloseEvent *event) override;
};
