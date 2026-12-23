#pragma once
#include <QMainWindow>
#include <QPointer>
#include "profile.h"
#include "user_notice.h"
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
class MouseArt;
class QStackedWidget;
class QDialog;
class Window : public QMainWindow {
    friend class WindowTestAccess;
public:
    Window();
    void requestExit();
    void showFromTray();
    void startBackground();
private:
    bool lastSessionSuccess=true, sessionConfigSaved=false;
    UserNotice::Failure lastFailure;
    void showFailure(const QString &raw,UserNotice::Operation operation,bool saved,bool unsavedChange=false);
    QStackedWidget *pages;
    QDialog *actionEditor;
    QLabel *editorHeading;
    QMap<int,QWidget *> actionPanels;
    void editButton(int cid);
    void refreshCallouts();
    QString currentModel="lift";
    QComboBox *deviceChoice;
    QMap<int,QComboBox *> extraActions;
    QMap<int,QLineEdit *> extraShortcuts;
    QWidget *extraPanel, *topPanel;
    QWidget *ringPanel;
    QPointer<QWidget> ringPreview;
    QVector<QComboBox *> ringChoices;
    QVector<QLineEdit *> ringShortcuts;
    QLabel *deviceTitle;
    MouseArt *mouseArt;
    void loadModel(const QString &model);
    QString profilePath()const;
    QString catalogPath()const;
    void configureDeviceUi();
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
    QComboBox *back=nullptr, *forward=nullptr, *middle=nullptr, *top=nullptr;
    QLineEdit *backShortcut=nullptr, *forwardShortcut=nullptr, *middleShortcut=nullptr, *topShortcut=nullptr;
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
