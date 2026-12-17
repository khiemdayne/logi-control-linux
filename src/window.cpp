#include "window.h"
#include "background_service.h"
#include "theme.h"
#include "theme_switch.h"
#include "input_test_dialog.h"
#include "autostart.h"
#include "focus_monitor.h"
#include <QInputDialog>
#include <QProcess>
#include <QApplication>
#include <QCheckBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QPlainTextEdit>
#include <QDateTime>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QSettings>
#include <QStandardPaths>
#include <QSignalBlocker>
#include <QStyle>
#include <QScrollArea>
#include "button_session.h"
#include "button_actions.h"
#include "devices.h"
#include "hidpp.h"
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QComboBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
class MouseArt : public QWidget {
public:
    explicit MouseArt(QWidget *parent = nullptr) : QWidget(parent) { setMinimumSize(230, 220); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        p.translate(width()/2.0, height()/2.0); const auto scale=qMin(width()/230.0,height()/300.0)*0.85;p.scale(scale,scale);
        QPainterPath body; body.moveTo(-60,120); body.cubicTo(-140,50,-80,-130,20,-130); body.cubicTo(105,-130,110,55,55,125); body.cubicTo(20,150,-20,140,-60,120);
        p.setPen(QPen(QColor("#737b8a"),2)); p.setBrush(QColor("#424958")); p.drawPath(body);
        p.setPen(QPen(QColor("#8992a4"),2)); p.drawLine(12,-122,30,12);
        p.setBrush(QColor("#b8f477")); p.setPen(Qt::NoPen); p.drawRoundedRect(QRectF(-7,-95,14,40),7,7);
        p.setBrush(QColor("#262c38")); p.drawRoundedRect(QRectF(-74,-12,15,34),6,6); p.drawRoundedRect(QRectF(-82,30,15,34),6,6);
        p.setPen(QColor("#bfc7d6")); p.drawText(QRectF(-50,70,100,30),Qt::AlignCenter,"LIFT");
    }
};
Window::Window() {
    setWindowTitle("Lift Control · Ubuntu"); resize(1000,760);
    const bool darkTheme=QSettings().value("theme","light").toString()=="dark";Theme::apply(darkTheme);
    auto *central = new QWidget; auto *scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);scroll->setWidget(central);setCentralWidget(scroll);
    auto *layout = new QHBoxLayout(central); layout->setContentsMargins(28,28,28,28); layout->setSpacing(35);
    auto *side = new QVBoxLayout;side->setSpacing(12);
    auto *brand = new QLabel("LIFT CONTROL"); brand->setObjectName("brand"); side->addWidget(brand);
    themeChoice=new ThemeSwitch;themeChoice->setObjectName("themeChoice");themeChoice->setChecked(darkTheme);side->addWidget(themeChoice);
    connect(themeChoice,&QAbstractButton::toggled,this,[](bool dark){QSettings settings;settings.setValue("theme",dark?"dark":"light");Theme::apply(dark);});
    side->addSpacing(20); side->addWidget(new QLabel("THIẾT BỊ")); side->addWidget(new QLabel("Logitech Lift Vertical"));
    devices = new QLabel; devices->setWordWrap(true); devices->setMaximumWidth(220); devices->setObjectName("muted"); side->addWidget(devices);
    scan = new QPushButton("Quét lại thiết bị"); side->addWidget(scan); connect(scan,&QPushButton::clicked,this,[this]{refresh();});
    auto *testMouse=new QPushButton("Kiểm tra chuột");testMouse->setObjectName("testMouse");side->addWidget(testMouse);
    connect(testMouse,&QPushButton::clicked,this,[this]{
        if(buttonSession->isRunning()){
            status->setText(diagnosticMode->isChecked()?"Đang kiểm tra: nhấn hai nút hông và nhấn con lăn.":"Bấm Dừng gán nút trước khi kiểm tra chuột.");
        }else if(probing || selected.path.isEmpty()){
            status->setText("Di chuyển Lift rồi bấm Quét lại thiết bị. Khi hiện tên chuột, bấm Kiểm tra chuột lần nữa.");
        }else{diagnosticMode->setChecked(true);toggleButtons();}
        if(auto *scroll=qobject_cast<QScrollArea *>(centralWidget()))scroll->ensureWidgetVisible(diagnosticLog);
    });
    auto *testInput=new QPushButton("Thử phím tắt");testInput->setObjectName("testInput");side->addWidget(testInput);
    connect(testInput,&QPushButton::clicked,this,[this]{auto *dialog=new InputTestDialog(this);dialog->show();});
    side->addStretch(); auto *version = new QLabel("0.14 · Bản phát triển\nUbuntu 24.04 / C++ / Qt"); version->setObjectName("muted"); side->addWidget(version); layout->addLayout(side,1);
    auto *main = new QVBoxLayout;main->setSpacing(12); auto *title = new QLabel("Thiết lập Lift của bạn"); title->setObjectName("title"); main->addWidget(title);
    auto *notice = new QLabel("Chỉnh DPI, gán nút và chạy nền cho Lift."); notice->setWordWrap(true); notice->setObjectName("muted"); main->addWidget(notice);
    auto *scopeRow=new QHBoxLayout;profileScope=new QComboBox;profileScope->setObjectName("profileScope");scopeRow->addWidget(profileScope,1);
    auto *addApp=new QPushButton("Thêm ứng dụng");addAppButton=addApp;scopeRow->addWidget(addApp);removeApp=new QPushButton("Xóa profile");removeApp->setObjectName("deleteAppProfile");removeApp->setEnabled(false);scopeRow->addWidget(removeApp);main->addLayout(scopeRow);
    connect(removeApp,&QPushButton::clicked,this,[this]{
        const auto id=profileScope->currentData().toString();if(id.isEmpty() || autoSwitchArmed || buttonSession->isRunning())return;
        auto changed=appProfiles;changed.profiles.remove(id);QString error;
        if(!changed.save(AppProfiles::defaultPath(),error)){status->setText("Không xóa được profile: "+error);return;}
        appProfiles=changed;reloadProfileScopes();populate(profile);removeApp->setEnabled(false);dpi->setEnabled(true);status->setText("Đã xóa profile "+id);
    });
    focusStatus=new QLabel("Chưa kết nối tiện ích GNOME");focusStatus->setWordWrap(true);focusStatus->setObjectName("focusStatus");main->addWidget(focusStatus);
    auto *installFocus=new QPushButton("Cài tiện ích chuyển profile GNOME");main->addWidget(installFocus);connect(installFocus,&QPushButton::clicked,this,[this]{installFocusExtension();});
    connect(addApp,&QPushButton::clicked,this,[this]{
        if(autoSwitchArmed || buttonSession->isRunning()){status->setText("Dừng gán nút trước khi thêm profile.");return;}
        bool ok=false;const auto id=QInputDialog::getText(this,"Thêm profile ứng dụng","Mở ứng dụng cần gán rồi quay lại đây. App ID (ví dụ firefox.desktop):",QLineEdit::Normal,lastExternalApp,&ok).trimmed();
        if(!ok)return;if(!AppProfiles::validId(id)){QMessageBox::warning(this,"App ID không hợp lệ","Dùng ID ứng dụng kết thúc bằng .desktop, ví dụ org.gnome.Terminal.desktop.");return;}
        if(!appProfiles.profiles.contains(id))appProfiles.profiles.insert(id,profile);reloadProfileScopes(id);populate(appProfiles.resolve(id,profile));
    });
    auto *row = new QHBoxLayout; row->addWidget(new MouseArt,1);
    auto *form = new QFormLayout; form->setSpacing(18);
    auto combo = []{ auto *c = new QComboBox; auto actions=Profile::actions();actions.removeAll("Native DPI");c->addItems(actions); return c; };
    back=combo(); forward=combo(); middle=combo();top=combo();top->insertItem(0,"Native DPI");top->setObjectName("topAction");back->setObjectName("backAction");forward->setObjectName("forwardAction");middle->setObjectName("middleAction");
    auto addButton=[&](const QString &label,QComboBox *choice,QLineEdit *&shortcut){
        auto *container=new QWidget;auto *box=new QVBoxLayout(container);box->setContentsMargins(0,0,0,0);box->setSpacing(6);
        shortcut=new QLineEdit;shortcut->setPlaceholderText("Ctrl+C hoặc Ctrl+Shift+V");
        shortcut->setToolTip("Nhập Win hoặc Meta để nhấn phím Windows riêng; ví dụ tổ hợp: Meta+D, Ctrl+C.");
        box->addWidget(choice);box->addWidget(shortcut);shortcut->hide();
        connect(choice,&QComboBox::currentTextChanged,this,[shortcut](const QString &text){shortcut->setVisible(text=="Keyboard shortcut");});
        form->addRow(label,container);
    };
    addButton("Nút hông sau",back,backShortcut);backShortcut->setObjectName("backShortcut");addButton("Nút hông trước",forward,forwardShortcut);addButton("Nhấn con lăn",middle,middleShortcut);addButton("Nút DPI gần con lăn",top,topShortcut);topShortcut->setObjectName("topShortcut");
    row->addLayout(form,1); main->addLayout(row);
    auto *dpiText = new QLabel; dpi = new QSlider(Qt::Horizontal); dpi->setRange(400,4000); dpi->setSingleStep(100); dpi->setPageStep(100);
    main->addWidget(new QLabel("ĐỘ NHẠY CON TRỎ")); main->addWidget(dpiText); main->addWidget(dpi);
    connect(dpi,&QSlider::valueChanged,this,[this,dpiText](int n){
        if(!selected.supportedDpi.isEmpty()){
            const auto &values=selected.supportedDpi;
            auto it=std::lower_bound(values.cbegin(),values.cend(),n);
            int nearest=it==values.cend()?values.last():*it;
            if(it!=values.cbegin() && n-*(it-1)<nearest-n)nearest=*(it-1);
            if(nearest!=n){dpi->setValue(nearest);return;}
        }
        dpiText->setText(QString::number(n)+" DPI");
    });
    status = new QLabel("Chưa áp dụng lên chuột."); status->setWordWrap(true); status->setObjectName("muted"); main->addWidget(status); main->addStretch();
    auto *buttons = new QHBoxLayout; auto *reset = new QPushButton("Đặt lại biểu mẫu");resetButton=reset; auto *save = new QPushButton("Lưu và áp dụng");saveButton=save;save->setObjectName("saveProfile"); buttons->addWidget(reset); buttons->addStretch(); apply = new QPushButton("Áp dụng DPI"); apply->setEnabled(false); buttons->addWidget(apply); buttons->addWidget(save); main->addLayout(buttons); layout->addLayout(main,3);
    buttonSession=new ButtonSession(this);
    buttonToggle=new QPushButton("Bật gán nút");buttonToggle->setObjectName("buttonToggle");buttonToggle->setEnabled(false);main->addWidget(buttonToggle);
    gestureEnabled=new QCheckBox("Gesture khi giữ nút");gestureEnabled->setObjectName("gestureEnabled");main->addWidget(gestureEnabled);
    gesturePanel=new QWidget;auto *gestureForm=new QFormLayout(gesturePanel);gestureForm->setContentsMargins(0,0,0,0);gestureForm->setSpacing(8);
    gestureButton=new QComboBox;gestureButton->addItem("Nút hông sau",0x53);gestureButton->addItem("Nút hông trước",0x56);gestureButton->addItem("Nhấn con lăn",0x52);gestureButton->addItem("Nút DPI gần con lăn",0xfd);
    gestureThreshold=new QSpinBox;gestureThreshold->setRange(40,2000);gestureThreshold->setSingleStep(20);gestureThreshold->setToolTip("Tăng ngưỡng để cần di chuyển nhiều hơn. Độ nhạy phụ thuộc DPI.");
    gestureUp=new QLineEdit;gestureDown=new QLineEdit;gestureLeft=new QLineEdit;gestureRight=new QLineEdit;
    gestureForm->addRow("Giữ nút",gestureButton);gestureForm->addRow("Ngưỡng di chuyển",gestureThreshold);
    gestureForm->addRow("Lên",gestureUp);gestureForm->addRow("Xuống",gestureDown);gestureForm->addRow("Trái",gestureLeft);gestureForm->addRow("Phải",gestureRight);
    auto *gestureHint=new QLabel("Giữ nút → di chuyển → nhả để chạy phím tắt. Con trỏ tạm dừng khi giữ. Nhấn thả tại chỗ dùng hành động nút đã chọn.");gestureHint->setWordWrap(true);gestureForm->addRow(gestureHint);
    main->addWidget(gesturePanel);gesturePanel->hide();connect(gestureEnabled,&QCheckBox::toggled,gesturePanel,&QWidget::setVisible);
    diagnosticMode=new QCheckBox("Kiểm tra nút/gesture — chỉ ghi sự kiện");diagnosticMode->setObjectName("diagnosticMode");main->addWidget(diagnosticMode);
    diagnosticLog=new QPlainTextEdit;diagnosticLog->setObjectName("diagnosticLog");diagnosticLog->setReadOnly(true);diagnosticLog->setMaximumBlockCount(200);diagnosticLog->setFixedHeight(150);diagnosticLog->setPlaceholderText("Bắt đầu kiểm tra rồi nhấn hai nút hông, nút giữa, nút DPI hoặc thực hiện gesture.");main->addWidget(diagnosticLog);diagnosticLog->hide();
    connect(diagnosticMode,&QCheckBox::toggled,this,[this](bool on){startupAttempted=true;diagnosticLog->setVisible(on);buttonToggle->setText(on?"Bắt đầu kiểm tra":"Bật gán nút");});
    connect(buttonSession,&ButtonSession::diagnosticEvent,this,[this](const QString &event){diagnosticLog->appendPlainText(QDateTime::currentDateTime().toString("HH:mm:ss.zzz")+" · "+event);});
    connect(buttonToggle,&QPushButton::clicked,this,[this]{toggleButtons();});
    connect(buttonSession,&QThread::started,this,[this]{updateControls();status->setText("Đang chuẩn bị xử lý nút…");});
    connect(buttonSession,&ButtonSession::ready,this,[this]{status->setText(diagnosticMode->isChecked()?"Đang kiểm tra: thử hai nút hông, nút giữa, nút DPI và gesture. Bấm Dừng để khôi phục nút.":"Gán nút chạy trong dịch vụ nền. Có thể đóng giao diện; bấm Dừng để khôi phục.");tray->setToolTip(diagnosticMode->isChecked()?"Lift Control · kiểm tra nút":"Lift Control · gán nút đang hoạt động");});
    connect(buttonSession,&ButtonSession::connected,this,[this](const QString &name,int battery,int currentDpi){devices->setText(name+"\n"+(battery<0?"Pin: chưa đọc được":QString("Pin: %1%").arg(battery))+"\n"+QString("DPI: %1").arg(currentDpi));});
    connect(buttonSession,&ButtonSession::recovering,this,[this](int attempt){status->setText(QString("Mất kết nối Lift. Đang chờ phục hồi (%1/6). Bấm Dừng để hủy.").arg(attempt));devices->setText("Lift tạm thời mất kết nối. Các phím ảo đã được giải phóng.");tray->setToolTip("Lift Control · đang chờ Lift");});
    connect(buttonSession,&ButtonSession::result,this,[this](const QString &message){status->setText(message);tray->setToolTip("Lift Control");});
    connect(buttonSession,&ButtonSession::ended,this,[this](bool success){if(!success){liveApplyPending=false;liveApplyAuto=false;autoSwitchArmed=false;switchPending=false;switchTimer->stop();}});
    connect(buttonSession,&QThread::finished,this,[this]{updateControls();if(!quitting)refresh();});
    perApp=new QCheckBox("Tự chuyển nút/gesture theo ứng dụng (DPI dùng chung)");perApp->setObjectName("perApp");main->addWidget(perApp);
    switchTimer=new QTimer(this);switchTimer->setSingleShot(true);switchTimer->setInterval(300);connect(switchTimer,&QTimer::timeout,this,[this]{requestProfileSwitch();});
    focusMonitor=new FocusMonitor(this);
    connect(focusMonitor,&FocusMonitor::changed,this,[this](const QString &id){
        if(!id.isEmpty() && id!="lift-control.desktop")lastExternalApp=id;
        focusStatus->setText(focusMonitor->isAvailable()?"Ứng dụng: "+(id.isEmpty()?QString("mặc định"):id):QString("Chưa kết nối tiện ích GNOME"));
        pendingAppId=id;if(autoSwitchArmed && !buttonSession->usesService())switchTimer->start();
    });
    connect(focusMonitor,&FocusMonitor::availabilityChanged,this,[this](bool online){
        if(!online){focusStatus->setText("Chưa kết nối tiện ích GNOME");pendingAppId.clear();if(autoSwitchArmed && !buttonSession->usesService())switchTimer->start();}
    });
    connect(perApp,&QCheckBox::toggled,this,[this](bool on){
        QSettings s;s.setValue("perApp",on);
        if(!on && autoSwitchArmed)stopAutoSwitch();
    });
    auto *preferences=new QVBoxLayout;preferences->setSpacing(8);
    autoApply=new QCheckBox("Tự áp dụng cấu hình đã lưu khi mở ứng dụng");
    closeToTray=new QCheckBox("Đóng cửa sổ để thu xuống khay hệ thống");
    auto *login=new QCheckBox("Chạy khi đăng nhập Ubuntu");
    QSettings settings;
    perApp->setChecked(settings.value("perApp",false).toBool());
    autoApply->setChecked(settings.value("autoApply",false).toBool());
    closeToTray->setChecked(settings.value("closeToTray",false).toBool());
    const auto configRoot=QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const bool loginEnabled=Autostart::enabled(configRoot);
    login->setChecked(loginEnabled);
    if(loginEnabled){QString migrationError;if(!Autostart::setEnabled(configRoot,QCoreApplication::applicationFilePath(),true,migrationError))status->setText("Không cập nhật được khởi động dịch vụ: "+migrationError);}
    connect(autoApply,&QCheckBox::toggled,this,[this](bool on){startupAttempted=true;QSettings s;s.setValue("autoApply",on);status->setText("Tùy chọn tự áp dụng có hiệu lực từ lần mở ứng dụng tiếp theo.");});
    connect(closeToTray,&QCheckBox::toggled,this,[](bool on){QSettings s;s.setValue("closeToTray",on);});
    connect(login,&QCheckBox::toggled,this,[this,login,configRoot](bool on){
        QString error;
        if(!Autostart::setEnabled(configRoot,QCoreApplication::applicationFilePath(),on,error)){
            const QSignalBlocker block(login);login->setChecked(!on);QMessageBox::warning(this,"Không lưu được tự khởi động",error);
        }
    });
    preferences->addWidget(autoApply);preferences->addWidget(closeToTray);preferences->addWidget(login);main->addLayout(preferences);
    tray=new QSystemTrayIcon(style()->standardIcon(QStyle::SP_ComputerIcon),this);
    tray->setToolTip("Lift Control");
    auto *menu=new QMenu(this);
    menu->addAction("Mở Lift Control",this,[this]{showFromTray();});
    menu->addAction("Dừng gán nút",this,[this]{if(buttonSession->isRunning() || autoSwitchArmed)toggleButtons();});
    menu->addSeparator();menu->addAction("Đóng giao diện",this,[this]{requestExit();});tray->setContextMenu(menu);tray->show();
    connect(tray,&QSystemTrayIcon::activated,this,[this](QSystemTrayIcon::ActivationReason reason){if(reason==QSystemTrayIcon::Trigger || reason==QSystemTrayIcon::DoubleClick)showFromTray();});
    auto *quit=new QPushButton("Đóng giao diện");side->addWidget(quit);connect(quit,&QPushButton::clicked,this,[this]{requestExit();});
    connect(apply,&QPushButton::clicked,this,[this]{applySelectedDpi();});
    connect(reset,&QPushButton::clicked,this,[this]{startupAttempted=true;populate(Profile{});status->setText("Đã đặt lại biểu mẫu. Bấm Lưu để ghi cấu hình.");});
    connect(save,&QPushButton::clicked,this,[this]{saveEditorProfile();});
    QString error;
    if(QFileInfo::exists(Profile::defaultPath())) {
        savedProfileValid=Profile::load(Profile::defaultPath(),profile,error);
        if(!savedProfileValid)status->setText("Không đọc được cấu hình: "+error+". Tệp hiện có được giữ nguyên.");
    }
    if(QFileInfo::exists(AppProfiles::defaultPath()) && !appProfiles.load(AppProfiles::defaultPath(),error))status->setText("Không đọc được profile ứng dụng: "+error);
    reloadProfileScopes();
    connect(profileScope,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{
        const auto id=profileScope->currentData().toString();populate(appProfiles.resolve(id,profile));updateControls();
    });
    discoveryTimer=new QTimer(this);discoveryTimer->setObjectName("discoveryTimer");discoveryTimer->setSingleShot(true);
    connect(discoveryTimer,&QTimer::timeout,this,[this]{
        if(quitting || buttonSession->isRunning() || autoSwitchArmed || liveApplyPending)return;
        if(probing){discoveryTimer->start(500);return;}refresh(true);
    });
    const bool hardwareEnabled=!QCoreApplication::arguments().contains("--no-hardware") && !QCoreApplication::arguments().contains("--smoke-test") && !QCoreApplication::arguments().contains("--screenshot");
    deviceMonitor=new DeviceMonitor(hardwareEnabled,this);
    connect(deviceMonitor,&DeviceMonitor::topologyChanged,this,[this](const QString &node,const QString &action,bool logitech){
        if(quitting || buttonSession->isRunning() || autoSwitchArmed || liveApplyPending)return;
        if(action=="remove" && node==selected.path){selected=Hidpp::Device{};devices->setText("Đã ngắt kết nối Lift.");updateControls();discoveryTimer->stop();discoveryBackoff.connected();}
        else if(logitech && action!="remove")scheduleDiscovery();
    });
    connect(deviceMonitor,&DeviceMonitor::resumed,this,[this]{scheduleDiscovery();});
    populate(profile);updateControls();discoveryBackoff.begin();refresh();
}
void Window::populate(const Profile &values){
    dpi->setValue(values.dpi);
    gestureEnabled->setChecked(values.gestures);gesturePanel->setVisible(values.gestures);
    gestureButton->setCurrentIndex(gestureButton->findData(values.gestureButton));gestureThreshold->setValue(values.gestureThreshold);
    gestureUp->setText(values.gestureUp);gestureDown->setText(values.gestureDown);gestureLeft->setText(values.gestureLeft);gestureRight->setText(values.gestureRight);
    auto fill=[](QComboBox *choice,QLineEdit *field,const QString &action){
        const bool shortcut=action.startsWith("Shortcut:");choice->setCurrentText(shortcut?"Keyboard shortcut":action);
        field->setText(shortcut?action.mid(9):QString());field->setVisible(shortcut);
    };
    fill(back,backShortcut,values.back);fill(forward,forwardShortcut,values.forward);fill(middle,middleShortcut,values.middle);fill(top,topShortcut,values.top);
}
bool Window::readForm(Profile &next,QString &error)const{
    next.dpi=dpi->value();next.gestures=gestureEnabled->isChecked();next.gestureButton=gestureButton->currentData().toInt();next.gestureThreshold=gestureThreshold->value();
    next.gestureUp=gestureUp->text().trimmed();next.gestureDown=gestureDown->text().trimmed();next.gestureLeft=gestureLeft->text().trimmed();next.gestureRight=gestureRight->text().trimmed();
    auto action=[](QComboBox *choice,QLineEdit *field){return choice->currentText()=="Keyboard shortcut"?"Shortcut:"+field->text().trimmed():choice->currentText();};
    next.back=action(back,backShortcut);next.forward=action(forward,forwardShortcut);next.middle=action(middle,middleShortcut);next.top=action(top,topShortcut);
    return next.valid(error);
}
void Window::refresh(bool quiet){
    if(probing || buttonSession->isRunning())return;
    if(quiet && (quitting || autoSwitchArmed || liveApplyPending))return;
    const auto args=QCoreApplication::arguments();
    if(!liveApplyPending && !switchPending && !diagnosticMode->isChecked() && !args.contains("--no-hardware") && !args.contains("--smoke-test") && !args.contains("--screenshot")){
        const auto state=Background::request({{"command","status"}},150);
        if(state["ok"].toBool() && state["running"].toBool()){
            selected=Background::deviceFromJson(state["device"].toObject());startupAttempted=true;autoSwitchArmed=state["automatic"].toBool();
            buttonSession->attach();devices->setText(selected.name+"\nĐã kết nối dịch vụ nền");updateControls();return;
        }
    }
    // The offscreen smoke test exercises layout without accessing hardware.
    if(QCoreApplication::arguments().contains("--smoke-test") || QCoreApplication::arguments().contains("--screenshot") || QCoreApplication::arguments().contains("--no-hardware")) {
        devices->setText("Chế độ kiểm tra giao diện. Không truy cập thiết bị."); return;
    }
    probing=true;quietProbe=quiet;updateControls();if(!quiet)scan->setText("Đang đọc thiết bị…");
    auto *watcher=new QFutureWatcher<Hidpp::ProbeResult>(this);
    connect(watcher,&QFutureWatcher<Hidpp::ProbeResult>::finished,this,[this,watcher,quiet]{completeDiscovery(watcher->result(),quiet);watcher->deleteLater();});
    watcher->setFuture(QtConcurrent::run([]{return Hidpp::probe();}));
}
void Window::completeDiscovery(const Hidpp::ProbeResult &result,bool quiet){
QStringList lines;const auto previous=selected;selected=Hidpp::Device{};int lifts=0;
        for(const auto &d:result.devices){
            if(d.isLift()){selected=d;++lifts;}
            lines.append(d.name+" · HID++ "+d.protocol);
            lines.append(d.isLift()?"Đã xác minh Lift phản hồi.":"Thiết bị khác Lift.");
            lines.append(d.batteryPercent<0?(d.batteryLevel.isEmpty()?"Pin: chưa đọc được":"Pin: "+d.batteryLevel):QString("Pin: %1%").arg(d.batteryPercent));
            lines.append(d.dpi<0?"DPI: chưa đọc được":QString("DPI hiện tại: %1").arg(d.dpi));
        }
        if(lines.isEmpty()) {
            const auto errors=result.diagnostics.join("\n");
            if(errors.contains("Permission denied"))lines.append("Chưa có quyền truy cập Lift/đầu thu. Bluetooth cần quy tắc quyền riêng; xem phần cấp quyền trong README, rồi kết nối lại và quét lại.");
            else if(errors.contains("No such file"))lines.append("Không truy cập được thiết bị HID trong môi trường hiện tại. Hãy chạy ứng dụng trên máy Ubuntu.");
            else lines.append("Chưa nhận được phản hồi từ Lift. Thử di chuyển chuột và quét lại.");
        }
        if(lifts!=1)selected=Hidpp::Device{};
        if(!selected.supportedDpi.isEmpty()) {
            const int low=qMax(400,selected.supportedDpi.first()), high=qMin(4000,selected.supportedDpi.last());
            if(low<=high)dpi->setRange(low,high);
            apply->setToolTip("Chỉ áp dụng DPI; chức năng nút chưa áp dụng.");
        }
        const bool keepCached=quiet && result.devices.isEmpty() && !previous.path.isEmpty() && QFileInfo::exists(previous.path);
        if(keepCached)selected=previous;
        else {devices->setText(lines.join("\n"));devices->setToolTip(result.diagnostics.join("\n"));}
        scan->setText("Quét lại thiết bị");probing=false;quietProbe=false;updateControls();if(liveApplyPending)finishLiveApply();else if(autoSwitchArmed && switchPending){if(!switchTimer->isActive())applyPendingProfile();}else maybeApplySaved();
        if(!selected.path.isEmpty()){discoveryBackoff.connected();discoveryTimer->stop();}
        else if(!result.accessDenied && !result.busy && !quitting){const int delay=discoveryBackoff.nextDelay();if(delay>=0)discoveryTimer->start(delay);}
 }
void Window::scheduleDiscovery(){
    if(quitting || buttonSession->isRunning() || autoSwitchArmed || liveApplyPending)return;
    discoveryBackoff.begin();discoveryTimer->start(500);
}
void Window::showFromTray(){showNormal();raise();activateWindow();}
void Window::startBackground(){
    if(QSystemTrayIcon::isSystemTrayAvailable())hide();
    else {showFromTray();status->setText("Khay hệ thống chưa sẵn sàng. Cửa sổ được giữ mở để bạn quản lý ứng dụng.");}
}
void Window::requestExit(){discoveryTimer->stop();liveApplyPending=false;autoSwitchArmed=false;switchPending=false;switchTimer->stop();quitting=true;close();}
void Window::closeEvent(QCloseEvent *event){
    if(!quitting && closeToTray->isChecked() && QSystemTrayIcon::isSystemTrayAvailable()){
        hide();event->ignore();return;
    }
    discoveryTimer->stop();liveApplyPending=false;autoSwitchArmed=false;switchPending=false;switchTimer->stop();quitting=true;
    if(probing || buttonSession->isRunning()){
        if(buttonSession->usesService())buttonSession->detach();else buttonSession->requestStop();hide();event->ignore();
        if(!closePending){
            closePending=true;auto *wait=new QTimer(this);
            connect(wait,&QTimer::timeout,this,[this,wait]{if(!probing && !buttonSession->isRunning()){wait->stop();close();}});wait->start(100);
        }
    }else{tray->hide();QMainWindow::closeEvent(event);}
}

void Window::applySelectedDpi(){
    if(probing || buttonSession->isRunning() || selected.path.isEmpty())return;
    startupAttempted=true;applyDpiValue(dpi->value(),false);
}
void Window::applyDpiValue(int requested,bool startSavedButtons){
    if(!selected.supportedDpi.contains(requested)){
        status->setText("Mức DPI này không được chuột hỗ trợ. Chọn một mức khác.");return;
    }
    probing=true;updateControls();
    status->setText("Đang áp dụng và đọc lại DPI…");
    auto *watcher=new QFutureWatcher<Hidpp::ApplyResult>(this);
    connect(watcher,&QFutureWatcher<Hidpp::ApplyResult>::finished,this,[this,watcher,startSavedButtons]{
        const auto result=watcher->result();if(result.success)selected.dpi=result.dpi;probing=false;updateControls();
        status->setText(result.success?QString("Đã xác nhận DPI trên chuột: %1. Chức năng nút chưa áp dụng.").arg(result.dpi):"Không xác nhận được DPI: "+result.error);
        watcher->deleteLater();
        if(startSavedButtons && result.success && !quitting)startSavedProfile();
        else refresh();
    });
    const auto device=selected;
    watcher->setFuture(QtConcurrent::run([device,requested]{return Hidpp::applyDpi(device,requested);}));
}

void Window::toggleButtons(){
    if(liveApplyPending){liveApplyPending=false;liveApplyAuto=false;stopAutoSwitch();status->setText("Đã hủy áp dụng thay đổi.");return;}
    if(autoSwitchArmed){stopAutoSwitch();status->setText("Đã hủy tự chuyển profile; đang khôi phục nút nếu có phiên hoạt động.");return;}
    if(buttonSession->isRunning()){
        autoSwitchArmed=false;switchPending=false;switchTimer->stop();buttonSession->requestStop();buttonToggle->setEnabled(false);status->setText("Đang dừng và khôi phục nút…");return;
    }
    if(probing || selected.path.isEmpty())return;
    Profile next;QString error;if(!readForm(next,error)){status->setText(error);return;}
    if(perApp->isChecked() && !diagnosticMode->isChecked()){
        if(!focusMonitor->isAvailable()){status->setText("Cài và bật tiện ích GNOME trước khi dùng tự chuyển profile.");return;}
        sessionBase=profileScope->currentData().toString().isEmpty()?next:profile;
        autoSwitchArmed=true;pendingAppId=focusMonitor->appId();switchPending=true;startupAttempted=true;updateControls();applyPendingProfile();return;
    }
    if(Buttons::mappings(next,diagnosticMode->isChecked()).isEmpty()){status->setText("Các nút đang dùng chức năng mặc định. Hãy đổi chức năng một nút trước.");return;}
    startupAttempted=true;startButtons(next);
}

void Window::startButtons(const Profile &next){
    if(quitting || probing || buttonSession->isRunning() || selected.path.isEmpty())return;
    Profile active=autoSwitchArmed && buttonSession->usesService()?sessionBase:next;if(selected.dpi>0)active.dpi=selected.dpi;
    if(diagnosticMode->isChecked())diagnosticLog->clear();
    buttonSession->configure(selected,active,diagnosticMode->isChecked(),autoSwitchArmed);buttonSession->start();updateControls();
}
void Window::maybeApplySaved(){
    if(quitting || startupAttempted || !autoApply->isChecked() || !savedProfileValid || selected.path.isEmpty())return;
    if(perApp->isChecked() && !focusMonitor->isAvailable())return;
    startupAttempted=true;startupProfile=profile;
    if(!selected.supportedDpi.contains(startupProfile.dpi)){status->setText("DPI đã lưu không được thiết bị hỗ trợ. Tự áp dụng đã dừng.");return;}
    if(selected.dpi!=startupProfile.dpi)applyDpiValue(startupProfile.dpi,true);
    else startSavedProfile();
}

void Window::reloadProfileScopes(const QString &id){
    const QSignalBlocker blocker(profileScope);profileScope->clear();profileScope->addItem("Profile mặc định",QString());
    for(auto it=appProfiles.profiles.cbegin();it!=appProfiles.profiles.cend();++it)profileScope->addItem(it.key(),it.key());
    const int index=profileScope->findData(id);profileScope->setCurrentIndex(index>=0?index:0);
}
void Window::saveEditorProfile(){
    if(quitting || probing || liveApplyPending)return;
    if(buttonSession->isRunning() || autoSwitchArmed){applyLiveChanges();return;}
    Profile next;QString error;if(!readForm(next,error)){QMessageBox::warning(this,"Không lưu được",error);return;}
    const auto id=profileScope->currentData().toString();
    if(!persistProfile(next,id,error)){QMessageBox::warning(this,"Không lưu được",error);return;}
    if(selected.path.isEmpty())status->setText("Đã lưu cấu hình. Chưa có Lift kết nối để áp dụng.");
    else if(Buttons::mappings(next,diagnosticMode->isChecked()).isEmpty() && !perApp->isChecked())status->setText("Đã lưu. Các nút đang dùng chức năng gốc.");
    else toggleButtons();
}
bool Window::persistProfile(const Profile &next,const QString &scope,QString &error){
    if(scope.isEmpty()){
        if(!next.save(Profile::defaultPath(),error))return false;profile=next;savedProfileValid=true;
    }else{
        auto value=next;value.dpi=profile.dpi;auto changed=appProfiles;changed.profiles[scope]=value;
        if(!changed.save(AppProfiles::defaultPath(),error))return false;appProfiles=changed;
    }
    return true;
}

void Window::requestProfileSwitch(){
    const auto target=appProfiles.profiles.contains(pendingAppId)?pendingAppId:QString();
    if(quitting || !autoSwitchArmed || (target==activeAppId && buttonSession->isRunning() && !switchPending))return;
    switchPending=true;
    if(buttonSession->isRunning()){buttonSession->requestStop();status->setText("Đang chuyển profile ứng dụng…");}
    else if(!probing)refresh();
}
void Window::applyPendingProfile(){
    if(quitting || !autoSwitchArmed || probing || buttonSession->isRunning())return;
    if(selected.path.isEmpty()){status->setText("Chờ Lift để chuyển profile.");return;}
    activeAppId=appProfiles.profiles.contains(pendingAppId)?pendingAppId:QString();switchPending=false;
    auto chosen=appProfiles.resolve(activeAppId,sessionBase);startButtons(chosen);
}
void Window::installFocusExtension(){
    QString archive=QCoreApplication::applicationDirPath()+"/extensions/lift-focus.zip";
    if(!QFileInfo::exists(archive))archive=QStandardPaths::locate(QStandardPaths::GenericDataLocation,"lift-control/extensions/lift-focus.zip");
    if(archive.isEmpty()){status->setText("Không tìm thấy gói tiện ích GNOME. Hãy build lại hoặc cài gói .deb mới.");return;}
    auto *process=new QProcess(this);process->setProgram("gnome-extensions");process->setArguments({"install","--force",archive});
    connect(process,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,[this,process](int code,QProcess::ExitStatus){
        const auto detail=QString::fromLocal8Bit(process->readAllStandardError());process->deleteLater();
        if(code!=0){status->setText("Cài tiện ích chưa thành công: "+detail);return;}
        auto *enable=new QProcess(this);enable->setProgram("gnome-extensions");enable->setArguments({"enable","lift-focus@lift-control.local"});
        connect(enable,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,[this,enable](int result,QProcess::ExitStatus){status->setText(result==0?"Đã bật tiện ích GNOME. Chờ kết nối profile.":"Đã cài tiện ích. Đăng xuất/đăng nhập lại, rồi bật Lift Control application profiles trong Extensions.");enable->deleteLater();});
        connect(enable,&QProcess::errorOccurred,this,[this,enable]{status->setText("Không chạy được gnome-extensions: "+enable->errorString());enable->deleteLater();});enable->start();
    });
    connect(process,&QProcess::errorOccurred,this,[this,process]{status->setText("Không chạy được gnome-extensions: "+process->errorString());process->deleteLater();});process->start();
}

void Window::startSavedProfile(){
    if(perApp->isChecked() && focusMonitor->isAvailable()){
        sessionBase=startupProfile;autoSwitchArmed=true;pendingAppId=focusMonitor->appId();switchPending=true;updateControls();applyPendingProfile();
    }else if(!Buttons::mappings(startupProfile).isEmpty())startButtons(startupProfile);
    else status->setText("DPI đã khớp cấu hình lưu; các nút dùng chức năng mặc định.");
}

void Window::stopAutoSwitch(){
    autoSwitchArmed=false;switchPending=false;switchTimer->stop();buttonSession->requestStop();updateControls();
}
void Window::updateControls(){
    const bool running=buttonSession->isRunning();
    const bool editable=!(probing && !quietProbe) && !liveApplyPending && !quitting;
    const bool manageProfiles=editable && !running && !autoSwitchArmed;
    const bool defaultScope=profileScope->currentData().toString().isEmpty();
    profileScope->setEnabled(manageProfiles);addAppButton->setEnabled(manageProfiles);removeApp->setEnabled(manageProfiles && !defaultScope);
    saveButton->setEnabled(editable && !probing);resetButton->setEnabled(editable);
    diagnosticMode->setEnabled(manageProfiles);gestureEnabled->setEnabled(editable);gesturePanel->setEnabled(editable);
    for(auto *choice:{back,forward,middle,top})choice->setEnabled(editable);
    for(auto *field:{backShortcut,forwardShortcut,middleShortcut,topShortcut})field->setEnabled(editable);
    bool hasTop=false;for(const auto &control:selected.controls)if(control.cid==0xfd && (control.flags&0x30)==0x30)hasTop=true;
    top->setToolTip("Native DPI giữ chức năng gốc. Chọn Keyboard shortcut để gán phím tắt.");
    if(!selected.path.isEmpty() && !hasTop){top->setEnabled(false);topShortcut->setEnabled(false);top->setToolTip("Thiết bị đang kết nối không công bố nút DPI có thể gán lại.");}
    dpi->setEnabled(manageProfiles && defaultScope);apply->setEnabled(manageProfiles && !probing && defaultScope && !selected.path.isEmpty() && !selected.supportedDpi.isEmpty());
    scan->setEnabled(!probing && !running && !liveApplyPending);
    perApp->setEnabled(!probing && !liveApplyPending && (!running || autoSwitchArmed));
    buttonToggle->setEnabled(running || autoSwitchArmed || liveApplyPending || (!probing && !selected.path.isEmpty() && selected.controlsFeature>0));
    buttonToggle->setText(liveApplyPending?"Hủy áp dụng thay đổi":running || autoSwitchArmed?(diagnosticMode->isChecked()?"Dừng kiểm tra":autoSwitchArmed?"Dừng tự chuyển profile":"Dừng gán nút"):(diagnosticMode->isChecked()?"Bắt đầu kiểm tra":"Bật gán nút"));
}
void Window::applyLiveChanges(){
    if(quitting || probing || liveApplyPending || (!buttonSession->isRunning() && !autoSwitchArmed))return;
    Profile next;QString error;if(!readForm(next,error)){status->setText(error);return;}
    liveApplyUnitId=selected.unitId;liveApplyProfile=next;liveApplyScope=profileScope->currentData().toString();liveApplyAuto=autoSwitchArmed;liveApplyPending=true;startupAttempted=true;
    autoSwitchArmed=false;switchPending=false;switchTimer->stop();
    status->setText("Đang nhả phím và khôi phục phiên cũ để áp dụng thay đổi…");buttonSession->requestStop();updateControls();
    if(!buttonSession->isRunning())refresh();
}
void Window::finishLiveApply(){
    if(!liveApplyPending || probing || buttonSession->isRunning() || quitting)return;
    const auto next=liveApplyProfile;const auto scope=liveApplyScope;const bool resumeAuto=liveApplyAuto;
    liveApplyPending=false;liveApplyAuto=false;
    QString error;
    if(selected.path.isEmpty())error="Chưa thấy Lift. Di chuyển chuột rồi bật gán nút để thử lại.";
    else if(!liveApplyUnitId.isEmpty() && selected.unitId!=liveApplyUnitId)error="Thiết bị đã thay đổi. Quét lại Lift rồi thử áp dụng.";
    else if(resumeAuto && !focusMonitor->isAvailable())error="Tiện ích GNOME mất kết nối. Chưa áp dụng profile mới.";
    else {
        try{const auto mapping=Buttons::mappings(next,resumeAuto || diagnosticMode->isChecked());if(!mapping.isEmpty())Buttons::validatePlan(selected,mapping,next.gestures?next.gestureButton:0);}
        catch(const std::exception &e){error=QString::fromUtf8(e.what());}
    }
    if(!error.isEmpty()){status->setText("Không áp dụng được: "+error);updateControls();return;}
    if(!persistProfile(next,scope,error)){status->setText("Không lưu được thay đổi: "+error);updateControls();return;}
    if(resumeAuto){
        if(scope.isEmpty())sessionBase=next;
        autoSwitchArmed=true;pendingAppId=focusMonitor->appId();switchPending=true;applyPendingProfile();
    }else if(!Buttons::mappings(next,diagnosticMode->isChecked()).isEmpty())startButtons(next);
    else status->setText("Đã lưu và áp dụng chức năng gốc cho các nút.");
    updateControls();
}
