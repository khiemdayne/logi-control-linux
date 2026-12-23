#include "window.h"
#include "background_service.h"
#include "ring_widget.h"
#include "ring_actions.h"
#include <QGridLayout>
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
#include <QStandardItemModel>
#include <QStackedWidget>
#include <QButtonGroup>
#include <QFrame>
#include <QToolButton>
#include <QStylePainter>
#include <QStyledItemDelegate>
#include <QStyleOptionComboBox>
#include <QPixmap>
#include <QDialog>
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
namespace {
QString actionCaption(const QString &value){
    static const QMap<QString,QString> captions{{"Back","Quay lại"},{"Forward","Tiến tới"},{"Middle click","Nhấn con lăn"},{"Play / Pause","Phát / tạm dừng"},{"Volume up","Tăng âm lượng"},{"Volume down","Giảm âm lượng"},{"Disabled","Không làm gì"},{"Keyboard shortcut","Phím tắt bàn phím"},{"Native","Giữ chức năng gốc"},{"Native DPI","DPI mặc định"}};
    return captions.value(value,value);
}
class ActionDelegate : public QStyledItemDelegate {
protected:
    void initStyleOption(QStyleOptionViewItem *option,const QModelIndex &index)const override{QStyledItemDelegate::initStyleOption(option,index);option->text=actionCaption(option->text);}
};
class ActionCombo : public QComboBox {
public:
    explicit ActionCombo(QWidget *parent=nullptr):QComboBox(parent){auto *delegate=new ActionDelegate;delegate->setParent(this);setItemDelegate(delegate);}
protected:
    void paintEvent(QPaintEvent *)override{
        QStyleOptionComboBox option;initStyleOption(&option);option.currentText=actionCaption(option.currentText);
        QStylePainter p(this);p.drawComplexControl(QStyle::CC_ComboBox,option);p.drawControl(QStyle::CE_ComboBoxLabel,option);
        const int x=width()-15,y=height()/2;p.setPen(Qt::NoPen);p.setBrush(palette().color(isEnabled()?QPalette::Active:QPalette::Disabled,QPalette::Text));QPolygon arrow;arrow<<QPoint(x-4,y-2)<<QPoint(x+4,y-2)<<QPoint(x,y+2);p.drawPolygon(arrow);
    }
};
}
class MouseArt : public QWidget {
    bool master=false;
    QPixmap liftPhoto{":/devices/lift.png"};
    QPixmap masterPhoto{":/devices/mx-master-4.png"};
    // Product bounds in each embedded transparent image, including edge padding.
    const QRectF liftSource{190,225,700,1010};
    const QRectF masterSource{100,20,880,1350};
    const QPixmap &photo()const{return master?masterPhoto:liftPhoto;}
    QRectF sourceRect()const{return master?masterSource:liftSource;}
    QRectF photoRect()const{
        QSizeF size=sourceRect().size();size.scale(QSizeF(qMax(1,width()-330),qMax(1,height()-42)),Qt::KeepAspectRatio);
        return QRectF(QPointF((width()-size.width())/2,(height()-36-size.height())/2),size);
    }
    QMap<int,QToolButton *> pins, labels;
    QMap<int,QPointF> anchors;
    void arrange(){
        const qreal scale=qMin((width()-300)/300.0,height()/380.0);
        const QPointF center(width()/2.0,height()/2.0-10);
        QMap<int,QPointF> positions{{0x52,{15,-98}},{0x53,{-82,-12}},{0x56,{-82,34}},{0xfd,{18,-39}},{0xc3,{-82,83}},{0xc4,{15,-40}},{0x1a0,{-35,65}}};
        for(auto it=pins.begin();it!=pins.end();++it){auto *pin=it.value();auto point=center+positions.value(it.key())*scale;
            if(!photo().isNull()){
                const QMap<int,QPointF> photoAnchors=master?QMap<int,QPointF>{{0x52,{.698,.256}},{0x53,{.472,.596}},{0x56,{.435,.504}},{0xc3,{.401,.401}},{0xc4,{.791,.439}},{0x1a0,{.280,.500}}}:QMap<int,QPointF>{{0x52,{.574,.200}},{0x53,{.284,.448}},{0x56,{.246,.345}},{0xfd,{.661,.359}}};
                const auto anchor=photoAnchors.value(it.key());const auto rect=photoRect();point=rect.topLeft()+QPointF(anchor.x()*rect.width(),anchor.y()*rect.height());
            }anchors[it.key()]=point;pin->setGeometry(qRound(point.x()-9),qRound(point.y()-9),18,18);const bool visible=master?it.key()!=0xfd:(it.key()==0x52 || it.key()==0x53 || it.key()==0x56 || it.key()==0xfd);pin->setVisible(visible);labels.value(it.key())->setVisible(visible);}
        for(bool left:{true,false}){
            QVector<QPair<int,int>> rows;
            for(auto it=labels.cbegin();it!=labels.cend();++it){const int cid=it.key();const bool onLeft=cid==0x53 || cid==0x56 || cid==0xc3 || (master && cid==0x1a0);if(onLeft==left && !(master?cid==0xfd:(cid==0xc3 || cid==0xc4 || cid==0x1a0)))rows.append({cid,qRound(anchors.value(cid).y()-18)});}
            std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a.second<b.second;});int y=24;for(const auto &row:rows){y=qMax(y,row.second);labels.value(row.first)->setGeometry(left?6:width()-176,y,170,38);y+=48;}
        }

    }
public:
    std::function<void(int)> choose;
    explicit MouseArt(QWidget *parent=nullptr):QWidget(parent){
        setObjectName("mousePreview");setMinimumSize(580,360);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        const QMap<int,int> numbers{{0x52,1},{0x53,2},{0x56,3},{0xfd,4},{0xc3,4},{0xc4,5},{0x1a0,6}};
        for(auto it=numbers.begin();it!=numbers.end();++it){auto *pin=new QToolButton(this);pin->setText("");pin->setObjectName(QString("mousePin_%1").arg(it.key()));pin->setProperty("mousePin",true);pin->setToolTip(Hidpp::controlName(it.key()));pin->setAccessibleName(Hidpp::controlName(it.key()));pin->setCursor(Qt::PointingHandCursor);const int cid=it.key();connect(pin,&QToolButton::clicked,this,[this,cid]{if(choose)choose(cid);});pins.insert(it.key(),pin);auto *label=new QToolButton(this);label->setProperty("callout",true);label->setObjectName(QString("mouseLabel_%1").arg(cid));label->setCursor(Qt::PointingHandCursor);connect(label,&QToolButton::clicked,this,[this,cid]{if(choose)choose(cid);});labels.insert(cid,label);}
    }
    void setAction(int cid,const QString &caption){if(auto *label=labels.value(cid)){label->setText(caption);label->setToolTip(caption);label->setAccessibleName(caption);pins.value(cid)->setToolTip(caption);pins.value(cid)->setAccessibleName(caption);}}
    void drawLines(QPainter &p){p.save();p.setPen(QPen(palette().color(QPalette::Mid),1));for(auto it=labels.cbegin();it!=labels.cend();++it){if(it.value()->isHidden())continue;const auto rect=it.value()->geometry();const bool left=rect.center().x()<width()/2;p.drawLine(anchors.value(it.key()),QPointF(left?rect.right():rect.left(),rect.center().y()));}p.restore();}
    void setMaster(bool value){master=value;setProperty("realPhoto",!photo().isNull());setProperty("photoModel",photo().isNull()?QString():master?QString("mx-master-4"):QString("lift"));setAccessibleName(master?"Ảnh MX Master 4":"Ảnh Logitech Lift");arrange();update();}
    void resizeEvent(QResizeEvent *event)override{QWidget::resizeEvent(event);arrange();}
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.setRenderHint(QPainter::SmoothPixmapTransform);
        if(!photo().isNull()){
            p.drawPixmap(photoRect(),photo(),sourceRect());drawLines(p);
            p.setPen(palette().color(QPalette::PlaceholderText));auto font=p.font();font.setPixelSize(11);p.setFont(font);p.drawText(QRectF(0,height()-26,width(),22),Qt::AlignCenter,"Bấm vào hành động để thay đổi");return;
        }
        drawLines(p);const qreal scale=qMin((width()-300)/300.0,height()/380.0);p.translate(width()/2.0,height()/2.0-10);p.scale(scale,scale);
        p.setPen(Qt::NoPen);p.setBrush(QColor(0,0,0,12));p.drawEllipse(QRectF(-103,109,210,38));
        QPainterPath body;
        if(master){body.moveTo(-106,88);body.cubicTo(-130,30,-84,-110,-20,-140);body.cubicTo(84,-168,108,-52,99,85);body.cubicTo(91,151,-65,169,-106,88);}
        else {body.moveTo(-69,125);body.cubicTo(-137,65,-100,-118,2,-141);body.cubicTo(110,-161,115,75,65,133);body.cubicTo(27,163,-35,155,-69,125);}
        QLinearGradient coating(-105,-115,100,140);coating.setColorAt(0,QColor("#555d65"));coating.setColorAt(.43,QColor("#353c43"));coating.setColorAt(1,QColor("#22292f"));
        p.setPen(QPen(QColor("#707880"),1.4));p.setBrush(coating);p.drawPath(body);
        QPainterPath seam;seam.moveTo(5,-135);seam.cubicTo(20,-75,42,-45,33,24);p.setPen(QPen(QColor("#79818a"),1.4));p.drawPath(seam);
        p.setPen(Qt::NoPen);p.setBrush(QColor("#1a2025"));p.drawRoundedRect(QRectF(2,-125,25,57),10,10);
        QLinearGradient wheel(2,-100,27,-100);wheel.setColorAt(0,QColor("#8d959d"));wheel.setColorAt(.5,QColor("#d1d5d9"));wheel.setColorAt(1,QColor("#727b84"));p.setBrush(wheel);p.drawRoundedRect(QRectF(7,-122,15,49),7,7);
        p.setPen(QPen(QColor("#5d6670"),.8));for(int y=-115;y<-75;y+=5)p.drawLine(9,y,20,y);
        p.setPen(QPen(QColor("#68727b"),1));p.setBrush(QColor("#20262c"));p.drawRoundedRect(QRectF(-100,-24,30,15),6,6);p.drawRoundedRect(QRectF(-100,22,30,15),6,6);
        if(master){p.setPen(Qt::NoPen);p.setBrush(QColor("#161c21"));p.drawRoundedRect(QRectF(-75,48,49,42),12,12);p.setPen(QPen(QColor("#68727b"),1));for(int x=-65;x<-30;x+=6)p.drawLine(x,57,x,79);}
        p.setPen(QColor("#a2abb3"));auto font=p.font();font.setPixelSize(12);font.setLetterSpacing(QFont::AbsoluteSpacing,1.5);p.setFont(font);p.drawText(QRectF(-75,107,150,22),Qt::AlignCenter,master?"MX MASTER 4":"LIFT");
        p.setPen(palette().color(QPalette::PlaceholderText));font.setPixelSize(11);font.setLetterSpacing(QFont::AbsoluteSpacing,0);p.setFont(font);p.drawText(QRectF(-145,160,290,22),Qt::AlignCenter,"Bấm vào hành động để thay đổi");
    }
};
class PageStack : public QStackedWidget {
public:
    QSize sizeHint()const override{return currentWidget()?currentWidget()->sizeHint():QSize(600,400);}
    QSize minimumSizeHint()const override{return currentWidget()?currentWidget()->minimumSizeHint():QSize(600,400);}
};
Window::Window() {
    setWindowTitle("Logi Control · Ubuntu"); resize(1160,800);
    const bool darkTheme=QSettings().value("theme","light").toString()=="dark";Theme::apply(darkTheme);
    auto *central = new QWidget;central->setObjectName("appRoot"); auto *scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);scroll->setWidget(central);setCentralWidget(scroll);
    auto *layout = new QHBoxLayout(central); layout->setContentsMargins(22,22,22,22); layout->setSpacing(24);
    pages=new PageStack;pages->setObjectName("settingsPages");
    auto page=[&](const QString &name,const QString &heading,const QString &hint){auto *widget=new QFrame;widget->setObjectName("card");auto *box=new QVBoxLayout(widget);box->setContentsMargins(24,22,24,22);box->setSpacing(16);auto *label=new QLabel(heading);label->setObjectName("sectionTitle");box->addWidget(label);auto *help=new QLabel(hint);help->setWordWrap(true);help->setObjectName("muted");box->addWidget(help);widget->setAccessibleName(name);pages->addWidget(widget);return box;};
    auto *buttonPage=page("Gán nút","Mỗi nút, một thao tác quen thuộc","Bấm nhãn bên cạnh chuột để chọn hành động hoặc gán phím tắt.");
    auto *dpiPage=page("Con trỏ","Di chuyển vừa tay bạn","DPI thấp cho thao tác chính xác. DPI cao giúp con trỏ đi xa hơn.");
    auto *gesturePage=page("Cử chỉ","Một nút, bốn hướng","Giữ nút và di chuyển chuột để thực hiện phím tắt.");
    auto *settingsPage=page("Cài đặt","Thiết lập theo cách bạn dùng","Khởi động cùng Ubuntu, profile ứng dụng và công cụ kiểm tra.");
    auto *side = new QVBoxLayout;side->setSpacing(12);side->setContentsMargins(4,4,4,4);
    auto *brand = new QLabel("LOGI CONTROL"); brand->setObjectName("brand"); side->addWidget(brand);
    themeChoice=new ThemeSwitch;themeChoice->setObjectName("themeChoice");themeChoice->setChecked(darkTheme);
    connect(themeChoice,&QAbstractButton::toggled,this,[](bool dark){QSettings settings;settings.setValue("theme",dark?"dark":"light");Theme::apply(dark);});
    side->addSpacing(20); side->addWidget(new QLabel("THIẾT BỊ")); deviceChoice=new ActionCombo;deviceChoice->setObjectName("deviceChoice");deviceChoice->addItem("Logitech Lift","lift");deviceChoice->addItem("MX Master 4","mx-master-4");side->addWidget(deviceChoice);
    devices = new QLabel; devices->setWordWrap(true); devices->setMaximumWidth(220); devices->setObjectName("muted"); side->addWidget(devices);
    scan = new QPushButton("Quét lại thiết bị"); side->addWidget(scan);scan->setObjectName("quietButton"); connect(scan,&QPushButton::clicked,this,[this]{refresh();});
    auto *testMouse=new QPushButton("Kiểm tra chuột");testMouse->setObjectName("testMouse");settingsPage->addWidget(testMouse);
    connect(testMouse,&QPushButton::clicked,this,[this]{
        pages->setCurrentIndex(3);
        if(buttonSession->isRunning()){
            status->setText(diagnosticMode->isChecked()?"Đang kiểm tra: nhấn hai nút hông và nhấn con lăn.":"Bấm Dừng gán nút trước khi kiểm tra chuột.");
        }else if(probing || selected.path.isEmpty()){
            status->setText("Di chuyển chuột rồi bấm Quét lại thiết bị. Khi hiện tên chuột, bấm Kiểm tra chuột lần nữa.");
        }else{diagnosticMode->setChecked(true);toggleButtons();}
        if(auto *scroll=qobject_cast<QScrollArea *>(centralWidget()))scroll->ensureWidgetVisible(diagnosticLog);
    });
    auto *testInput=new QPushButton("Thử phím tắt");testInput->setObjectName("testInput");settingsPage->addWidget(testInput);
    connect(testInput,&QPushButton::clicked,this,[this]{auto *dialog=new InputTestDialog(this);dialog->show();});
    side->addSpacing(12);auto *navigation=new QButtonGroup(this);navigation->setExclusive(true);
    int pageIndex=0;for(const auto &label:QStringList{"Gán nút","Con trỏ & DPI","Cử chỉ","Cài đặt"}){auto *item=new QPushButton(label);item->setObjectName(QString("nav%1").arg(pageIndex));item->setProperty("navigation",true);item->setCheckable(true);item->setMinimumHeight(46);navigation->addButton(item,pageIndex);side->addWidget(item);const int index=pageIndex++;connect(item,&QPushButton::clicked,this,[this,index]{pages->setCurrentIndex(index);});if(index==0)item->setChecked(true);}
    connect(pages,&QStackedWidget::currentChanged,this,[this,navigation](int index){if(auto *button=navigation->button(index))button->setChecked(true);pages->updateGeometry();if(auto *scroll=qobject_cast<QScrollArea *>(centralWidget()))scroll->ensureVisible(0,0);});
    side->addStretch();side->addWidget(themeChoice); auto *version = new QLabel("0.18 · Logi Control Linux"); version->setObjectName("muted"); side->addWidget(version); auto *sidebar=new QWidget;sidebar->setFixedWidth(224);sidebar->setLayout(side);layout->addWidget(sidebar);
    auto *main = new QVBoxLayout;main->setSpacing(16); auto *title = new QLabel("Thiết lập chuột của bạn"); deviceTitle=title;title->setObjectName("title"); main->addWidget(title);
    auto *notice = new QLabel("Không gian riêng cho chuột của bạn."); notice->setWordWrap(true); notice->setObjectName("muted"); main->addWidget(notice);
    auto *scopeRow=new QHBoxLayout;profileScope=new ActionCombo;profileScope->setObjectName("profileScope");scopeRow->addWidget(new QLabel("Dùng cho"));scopeRow->addWidget(profileScope,1);
    auto *addApp=new QPushButton("Thêm ứng dụng");addAppButton=addApp;removeApp=new QPushButton("Xóa profile");removeApp->setObjectName("deleteAppProfile");removeApp->setEnabled(false);auto *appManagement=new QHBoxLayout;appManagement->addWidget(addApp);appManagement->addWidget(removeApp);settingsPage->addLayout(appManagement);main->addLayout(scopeRow);
    connect(removeApp,&QPushButton::clicked,this,[this]{
        const auto id=profileScope->currentData().toString();if(id.isEmpty() || autoSwitchArmed || buttonSession->isRunning())return;
        auto changed=appProfiles;changed.profiles.remove(id);QString error;
        if(!changed.save(catalogPath(),error)){status->setText("Không xóa được profile: "+error);return;}
        appProfiles=changed;reloadProfileScopes();populate(profile);removeApp->setEnabled(false);dpi->setEnabled(true);status->setText("Đã xóa profile "+id);
    });
    focusStatus=new QLabel("Chưa kết nối tiện ích GNOME");focusStatus->setWordWrap(true);focusStatus->setObjectName("focusStatus");settingsPage->addWidget(focusStatus);
    auto *installFocus=new QPushButton("Cài tiện ích chuyển profile GNOME");settingsPage->addWidget(installFocus);connect(installFocus,&QPushButton::clicked,this,[this]{installFocusExtension();});
    connect(addApp,&QPushButton::clicked,this,[this]{
        if(autoSwitchArmed || buttonSession->isRunning()){status->setText("Dừng gán nút trước khi thêm profile.");return;}
        bool ok=false;const auto id=QInputDialog::getText(this,"Thêm profile ứng dụng","Mở ứng dụng cần gán rồi quay lại đây. App ID (ví dụ firefox.desktop):",QLineEdit::Normal,lastExternalApp,&ok).trimmed();
        if(!ok)return;if(!AppProfiles::validId(id)){QMessageBox::warning(this,"App ID không hợp lệ","Dùng ID ứng dụng kết thúc bằng .desktop, ví dụ org.gnome.Terminal.desktop.");return;}
        if(!appProfiles.profiles.contains(id))appProfiles.profiles.insert(id,profile);reloadProfileScopes(id);populate(appProfiles.resolve(id,profile));
    });
    main->addWidget(pages,1);
    mouseArt=new MouseArt;buttonPage->addWidget(mouseArt,1);
    actionEditor=new QDialog(this);actionEditor->setObjectName("actionEditor");actionEditor->setWindowTitle("Chọn hành động");actionEditor->setMinimumWidth(370);
    auto *editorLayout=new QVBoxLayout(actionEditor);editorLayout->setContentsMargins(24,24,24,24);editorLayout->setSpacing(16);
    editorHeading=new QLabel;editorHeading->setObjectName("sectionTitle");editorLayout->addWidget(editorHeading);
    auto combo=[] {auto *c=new ActionCombo;auto actions=Profile::actions();actions.removeAll("Native DPI");c->addItems(actions);return c;};
    auto addEditor=[&](int cid,QComboBox *choice,QLineEdit *&shortcut,QVBoxLayout *parent){
        auto *container=new QWidget;auto *box=new QVBoxLayout(container);box->setContentsMargins(0,0,0,0);box->setSpacing(10);
        box->addWidget(new QLabel("Hành động"));box->addWidget(choice);shortcut=new QLineEdit;shortcut->setPlaceholderText("Ví dụ: Win, Meta+D, Ctrl+C");box->addWidget(shortcut);shortcut->hide();
        connect(choice,&QComboBox::currentTextChanged,this,[this,shortcut](const QString &text){shortcut->setVisible(text=="Keyboard shortcut");refreshCallouts();});connect(shortcut,&QLineEdit::textChanged,this,[this]{refreshCallouts();});
        parent->addWidget(container);actionPanels.insert(cid,container);return container;
    };
    back=combo();forward=combo();middle=combo();top=combo();top->insertItem(0,"Native DPI");
    back->setObjectName("backAction");forward->setObjectName("forwardAction");middle->setObjectName("middleAction");top->setObjectName("topAction");
    addEditor(0x53,back,backShortcut,editorLayout);backShortcut->setObjectName("backShortcut");addEditor(0x56,forward,forwardShortcut,editorLayout);addEditor(0x52,middle,middleShortcut,editorLayout);
    topPanel=addEditor(0xfd,top,topShortcut,editorLayout);topShortcut->setObjectName("topShortcut");
    extraPanel=new QWidget;auto *extraLayout=new QVBoxLayout(extraPanel);extraLayout->setContentsMargins(0,0,0,0);editorLayout->addWidget(extraPanel);
    for(int cid:{0xc3,0xc4,0x1a0}){auto *choice=combo();choice->insertItem(0,"Native");choice->setObjectName(QString("extraAction_%1").arg(cid));QLineEdit *field=nullptr;addEditor(cid,choice,field,extraLayout);field->setObjectName(QString("extraShortcut_%1").arg(cid));extraActions.insert(cid,choice);extraShortcuts.insert(cid,field);}
    extraActions.value(0x1a0)->insertItem(1,"Actions Ring");
    ringPanel=new QWidget;ringPanel->setObjectName("ringSettings");auto *ringLayout=new QVBoxLayout(ringPanel);ringLayout->setContentsMargins(0,0,0,0);
    auto *ringHelp=new QLabel("Nhấn rồi nhả Haptic để mở menu. Bấm một biểu tượng để chạy; bấm × hoặc Esc để hủy.");ringHelp->setWordWrap(true);ringLayout->addWidget(ringHelp);
    auto *grid=new QGridLayout;ringLayout->addLayout(grid);
    for(int index=0;index<8;++index){auto *cell=new QWidget;auto *box=new QVBoxLayout(cell);box->setContentsMargins(0,0,8,8);box->addWidget(new QLabel(QString("Ô %1 · theo chiều kim đồng hồ").arg(index+1)));auto *choice=new ActionCombo;choice->setObjectName(QString("ringChoice_%1").arg(index));for(const auto &action:Ring::choices())choice->addItem(Ring::label(action),action);box->addWidget(choice);auto *shortcut=new QLineEdit;shortcut->setObjectName(QString("ringShortcut_%1").arg(index));shortcut->setPlaceholderText("Ví dụ Ctrl+Shift+C");box->addWidget(shortcut);shortcut->hide();ringChoices.append(choice);ringShortcuts.append(shortcut);connect(choice,QOverload<int>::of(&QComboBox::currentIndexChanged),shortcut,[choice,shortcut]{shortcut->setVisible(choice->currentData().toString()=="Keyboard shortcut");});grid->addWidget(cell,index/2,index%2);}
    auto *previewRing=new QPushButton("Xem thử Actions Ring");previewRing->setObjectName("previewRing");ringLayout->addWidget(previewRing);connect(previewRing,&QPushButton::clicked,this,[this]{Profile value;QString error;if(!readForm(value,error)){QMessageBox::warning(actionEditor,"Cấu hình chưa hợp lệ",error);return;}if(ringPreview)ringPreview->close();auto *ring=new RingWidget(value.ringActions);ringPreview=ring;ring->setAttribute(Qt::WA_DeleteOnClose);ring->selected=[this,ring,actions=value.ringActions](int index){if(index>=0)status->setText("Xem thử: "+Ring::label(actions.value(index))+". Chưa phát hành động.");ring->close();};ring->open();});
    editorLayout->addWidget(ringPanel);ringPanel->hide();connect(extraActions.value(0x1a0),&QComboBox::currentTextChanged,this,[this](const QString &action){ringPanel->setVisible(action=="Actions Ring");actionEditor->adjustSize();});
    auto *editorSave=new QPushButton("Lưu và áp dụng");editorSave->setObjectName("editorSave");editorLayout->addWidget(editorSave);
    connect(editorSave,&QPushButton::clicked,this,[this]{Profile next;QString error;if(!readForm(next,error)){QMessageBox::warning(actionEditor,"Cấu hình chưa hợp lệ",error);return;}saveEditorProfile();actionEditor->hide();});
    mouseArt->choose=[this](int cid){editButton(cid);};
    auto *dpiText = new QLabel; dpi = new QSlider(Qt::Horizontal); dpi->setRange(400,4000); dpi->setSingleStep(100); dpi->setPageStep(100);
    dpiText->setObjectName("dpiValue");dpiText->setAlignment(Qt::AlignCenter);dpiPage->addStretch();dpiPage->addWidget(dpiText);dpiPage->addWidget(dpi);auto *rangeHint=new QLabel("Chọn mức phù hợp, sau đó bấm Áp dụng DPI.");rangeHint->setAlignment(Qt::AlignCenter);rangeHint->setObjectName("muted");dpiPage->addWidget(rangeHint);dpiPage->addStretch();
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
    status = new QLabel("Chưa áp dụng lên chuột."); status->setWordWrap(true); status->setObjectName("statusMessage");status->setTextFormat(Qt::AutoText);status->setTextInteractionFlags(Qt::TextBrowserInteraction);status->setOpenExternalLinks(false);main->addWidget(status);
    connect(status,&QLabel::linkActivated,this,[this](const QString &link){if(link!="details")return;QMessageBox box(QMessageBox::Warning,lastFailure.title,lastFailure.reason+"\n\n"+lastFailure.action,QMessageBox::Ok,this);box.setTextFormat(Qt::PlainText);box.setDetailedText(lastFailure.details);box.exec();});
    auto *buttons = new QHBoxLayout; auto *reset = new QPushButton("Đặt lại");resetButton=reset; auto *save = new QPushButton("Lưu và áp dụng");saveButton=save;save->setObjectName("saveProfile"); buttons->addWidget(reset); buttons->addStretch(); apply = new QPushButton("Áp dụng DPI"); apply->setEnabled(false); dpiPage->addWidget(apply,0,Qt::AlignRight); buttons->addWidget(save); main->addLayout(buttons); layout->addLayout(main,3);
    buttonSession=new ButtonSession(this);
    buttonToggle=new QPushButton("Bật gán nút");buttonToggle->setObjectName("buttonToggle");buttonToggle->setEnabled(false);buttons->insertWidget(1,buttonToggle);
    gestureEnabled=new QCheckBox("Bật cử chỉ khi giữ nút");gestureEnabled->setObjectName("gestureEnabled");gesturePage->addWidget(gestureEnabled);
    gesturePanel=new QWidget;auto *gestureForm=new QFormLayout(gesturePanel);gestureForm->setContentsMargins(0,0,0,0);gestureForm->setSpacing(8);
    gestureButton=new ActionCombo;gestureButton->addItem("Nút hông sau",0x53);gestureButton->addItem("Nút hông trước",0x56);gestureButton->addItem("Nhấn con lăn",0x52);gestureButton->addItem("Nút DPI gần con lăn",0xfd);
    gestureThreshold=new QSpinBox;gestureThreshold->setRange(40,2000);gestureThreshold->setSingleStep(20);gestureThreshold->setToolTip("Tăng ngưỡng để cần di chuyển nhiều hơn. Độ nhạy phụ thuộc DPI.");
    gestureUp=new QLineEdit;gestureDown=new QLineEdit;gestureLeft=new QLineEdit;gestureRight=new QLineEdit;
    gestureForm->addRow("Giữ nút",gestureButton);gestureForm->addRow("Ngưỡng di chuyển",gestureThreshold);
    gestureForm->addRow("Lên",gestureUp);gestureForm->addRow("Xuống",gestureDown);gestureForm->addRow("Trái",gestureLeft);gestureForm->addRow("Phải",gestureRight);
    auto *gestureHint=new QLabel("Giữ nút → di chuyển → nhả để chạy phím tắt. Con trỏ tạm dừng khi giữ. Nhấn thả tại chỗ dùng hành động nút đã chọn. Với nút bổ sung, hãy gán hành động cụ thể thay cho Native nếu muốn dùng cả nhấn tại chỗ.");gestureHint->setWordWrap(true);gestureForm->addRow(gestureHint);
    gesturePage->addWidget(gesturePanel);gesturePage->addStretch();gesturePanel->setEnabled(false);connect(gestureEnabled,&QCheckBox::toggled,gesturePanel,&QWidget::setEnabled);
    diagnosticMode=new QCheckBox("Kiểm tra nút/gesture — chỉ ghi sự kiện");diagnosticMode->setObjectName("diagnosticMode");settingsPage->addWidget(diagnosticMode);
    diagnosticLog=new QPlainTextEdit;diagnosticLog->setObjectName("diagnosticLog");diagnosticLog->setReadOnly(true);diagnosticLog->setMaximumBlockCount(200);diagnosticLog->setFixedHeight(150);diagnosticLog->setPlaceholderText("Bắt đầu kiểm tra rồi nhấn hai nút hông, nút giữa, nút DPI hoặc thực hiện gesture.");settingsPage->addWidget(diagnosticLog);diagnosticLog->hide();
    connect(diagnosticMode,&QCheckBox::toggled,this,[this](bool on){startupAttempted=true;diagnosticLog->setVisible(on);buttonToggle->setText(on?"Bắt đầu kiểm tra":"Bật gán nút");updateControls();});
    connect(buttonSession,&ButtonSession::diagnosticEvent,this,[this](const QString &event){diagnosticLog->appendPlainText(QDateTime::currentDateTime().toString("HH:mm:ss.zzz")+" · "+event);});
    connect(buttonToggle,&QPushButton::clicked,this,[this]{toggleButtons();});
    connect(buttonSession,&QThread::started,this,[this]{lastSessionSuccess=true;updateControls();status->setText("Đang chuẩn bị xử lý nút…");});
    connect(buttonSession,&ButtonSession::ready,this,[this]{status->setText(diagnosticMode->isChecked()?"Đang kiểm tra: thử hai nút hông, nút giữa, nút DPI và gesture. Bấm Dừng để khôi phục nút.":"Gán nút chạy trong dịch vụ nền. Có thể đóng giao diện; bấm Dừng để khôi phục.");tray->setToolTip(diagnosticMode->isChecked()?"Lift Control · kiểm tra nút":"Lift Control · gán nút đang hoạt động");});
    connect(buttonSession,&ButtonSession::connected,this,[this](const QString &name,int battery,int currentDpi){devices->setText(name+"\n"+(battery<0?"Pin: chưa đọc được":QString("Pin: %1%").arg(battery))+"\n"+QString("DPI: %1").arg(currentDpi));});
    connect(buttonSession,&ButtonSession::ringProblem,this,[this](const QString &raw){showFailure(raw,UserNotice::Operation::Ring,sessionConfigSaved);});
    connect(buttonSession,&ButtonSession::recovering,this,[this](int attempt){status->setText(QString("Mất kết nối chuột. Đang chờ phục hồi (%1/6). Bấm Dừng để hủy.").arg(attempt));devices->setText("Chuột tạm thời mất kết nối. Các phím ảo đã được giải phóng.");tray->setToolTip("Lift Control · đang chờ Lift");});
    connect(buttonSession,&ButtonSession::result,this,[this](const QString &message){
        if(!lastSessionSuccess)showFailure(message,diagnosticMode->isChecked()?UserNotice::Operation::Diagnostic:UserNotice::Operation::Buttons,sessionConfigSaved);
        else if(!liveApplyPending && !switchPending)status->setText(message);
        tray->setToolTip("Lift Control");
    });
    connect(buttonSession,&ButtonSession::ended,this,[this](bool success){lastSessionSuccess=success;if(!success){liveApplyPending=false;liveApplyAuto=false;autoSwitchArmed=false;switchPending=false;switchTimer->stop();}});
    connect(buttonSession,&QThread::finished,this,[this]{updateControls();if(!quitting)refresh();});
    perApp=new QCheckBox("Tự chuyển nút/gesture theo ứng dụng (DPI dùng chung)");perApp->setObjectName("perApp");settingsPage->addWidget(perApp);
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
    preferences->addWidget(autoApply);preferences->addWidget(closeToTray);preferences->addWidget(login);settingsPage->addLayout(preferences);settingsPage->addStretch();
    tray=new QSystemTrayIcon(style()->standardIcon(QStyle::SP_ComputerIcon),this);
    tray->setToolTip("Lift Control");
    auto *menu=new QMenu(this);
    menu->addAction("Mở Lift Control",this,[this]{showFromTray();});
    menu->addAction("Dừng gán nút",this,[this]{if(buttonSession->isRunning() || autoSwitchArmed)toggleButtons();});
    menu->addSeparator();menu->addAction("Đóng giao diện",this,[this]{requestExit();});tray->setContextMenu(menu);tray->show();
    connect(tray,&QSystemTrayIcon::activated,this,[this](QSystemTrayIcon::ActivationReason reason){if(reason==QSystemTrayIcon::Trigger || reason==QSystemTrayIcon::DoubleClick)showFromTray();});
    auto *quit=new QPushButton("Đóng giao diện");side->addWidget(quit);connect(quit,&QPushButton::clicked,this,[this]{requestExit();});
    connect(apply,&QPushButton::clicked,this,[this]{applySelectedDpi();});
    connect(reset,&QPushButton::clicked,this,[this]{startupAttempted=true;populate(Profile::forModel(currentModel));status->setText("Đã đặt lại biểu mẫu. Bấm Lưu để ghi cấu hình.");});
    connect(save,&QPushButton::clicked,this,[this]{saveEditorProfile();});
    QString error;
    if(QFileInfo::exists(profilePath())) {
        savedProfileValid=Profile::load(profilePath(),profile,error);
        if(!savedProfileValid)status->setText("Không đọc được cấu hình: "+error+". Tệp hiện có được giữ nguyên.");
    }
    if(QFileInfo::exists(catalogPath()) && !appProfiles.load(catalogPath(),error))status->setText("Không đọc được profile ứng dụng: "+error);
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
        if(action=="remove" && node==selected.path){selected=Hidpp::Device{};devices->setText("Đã ngắt kết nối chuột.");updateControls();discoveryTimer->stop();discoveryBackoff.connected();}
        else if(logitech && action!="remove")scheduleDiscovery();
    });
    connect(deviceMonitor,&DeviceMonitor::resumed,this,[this]{scheduleDiscovery();});
    const auto preferred=QSettings().value("selectedModel","lift").toString();loadModel(preferred=="mx-master-4"?preferred:QString("lift"));
    connect(deviceChoice,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{
        if(buttonSession->isRunning() || probing || liveApplyPending)return;
        selected=Hidpp::Device{};QSettings().setValue("selectedModel",deviceChoice->currentData().toString());loadModel(deviceChoice->currentData().toString());startupAttempted=false;updateControls();
        discoveryBackoff.begin();refresh();
    });
    populate(profile);updateControls();discoveryBackoff.begin();refresh();
}
void Window::showFailure(const QString &raw,UserNotice::Operation operation,bool saved,bool unsavedChange){
    lastFailure=UserNotice::explain(raw,operation);
    QString persisted;
    if(operation==UserNotice::Operation::Buttons)persisted=saved?(lastFailure.stateUnknown?"Cấu hình này đã được lưu.":"Cấu hình này đã được lưu; gán nút hiện chưa hoạt động."):(unsavedChange?"Thay đổi lần này chưa được lưu và chưa được áp dụng.":"Chưa xác nhận cấu hình đang chỉnh đã được lưu.");
    if(operation==UserNotice::Operation::Save)persisted="Thay đổi lần này chưa được lưu và chưa được áp dụng.";
    const auto titleColor=qApp->palette().color(QPalette::Window).lightness()<128?QString("#ffd18a"):QString("#8a4315");
    const auto linkColor=qApp->palette().color(QPalette::Highlight).name();
    status->setText("<b style=\"color:"+titleColor+"\">"+lastFailure.title.toHtmlEscaped()+"</b><br>"+lastFailure.reason.toHtmlEscaped()+"<br><b>Cách xử lý:</b> "+lastFailure.action.toHtmlEscaped()+(persisted.isEmpty()?QString():"<br>"+persisted.toHtmlEscaped())+"<br><a href=\"details\" style=\"color:"+linkColor+"\">Chi tiết kỹ thuật</a>");
    if(auto *scroll=qobject_cast<QScrollArea *>(centralWidget()))QTimer::singleShot(0,this,[this,scroll]{scroll->ensureWidgetVisible(status);});
}
void Window::editButton(int cid){
    auto *choice=cid==0x53?back:cid==0x56?forward:cid==0x52?middle:cid==0xfd?top:extraActions.value(cid);
    if(!choice || !choice->isEnabled())return;
    for(auto it=actionPanels.cbegin();it!=actionPanels.cend();++it)it.value()->setVisible(it.key()==cid);
    extraPanel->setVisible(extraActions.contains(cid));
    ringPanel->setVisible(cid==0x1a0 && extraActions.value(0x1a0)->currentText()=="Actions Ring");
    editorHeading->setText(cid==0x53?"Quay lại":cid==0x56?"Tiến tới":Hidpp::controlName(cid));
    actionEditor->adjustSize();actionEditor->show();actionEditor->raise();choice->setFocus();
}
void Window::refreshCallouts(){
    // Controls are connected only after all editors have been constructed.
    if(!back || !forward || !middle || !top || !backShortcut || !forwardShortcut || !middleShortcut || !topShortcut)return;
    auto caption=[](QComboBox *choice,QLineEdit *field,const QString &native){if(choice->currentText()=="Keyboard shortcut")return field->text().trimmed().isEmpty()?QString("Gán phím tắt"):field->text().trimmed();if(choice->currentText()=="Native" || choice->currentText()=="Native DPI")return native;return actionCaption(choice->currentText());};
    mouseArt->setAction(0x52,caption(middle,middleShortcut,"Nhấn con lăn"));mouseArt->setAction(0x53,caption(back,backShortcut,"Quay lại"));mouseArt->setAction(0x56,caption(forward,forwardShortcut,"Tiến tới"));mouseArt->setAction(0xfd,caption(top,topShortcut,"DPI mặc định"));
    for(auto it=extraActions.cbegin();it!=extraActions.cend();++it)mouseArt->setAction(it.key(),caption(it.value(),extraShortcuts.value(it.key()),it.key()==0xc3?"Gesture":it.key()==0xc4?"SmartShift":"Haptic"));
}
QString Window::profilePath()const{return Profile::defaultPath(currentModel);}
QString Window::catalogPath()const{return AppProfiles::defaultPath(currentModel);}
void Window::loadModel(const QString &model){
    actionEditor->hide();currentModel=model;const QSignalBlocker block(deviceChoice);deviceChoice->setCurrentIndex(deviceChoice->findData(model));
    profile=Profile::forModel(model);appProfiles=AppProfiles{};savedProfileValid=false;QString error;
    if(QFileInfo::exists(profilePath())){
        savedProfileValid=Profile::load(profilePath(),profile,error) && profile.model==model;
        if(!savedProfileValid){profile=Profile::forModel(model);status->setText("Không đọc được cấu hình thiết bị: "+error);}
    }
    if(QFileInfo::exists(catalogPath()) && !appProfiles.load(catalogPath(),error))status->setText(error);
    reloadProfileScopes();configureDeviceUi();populate(profile);
}
void Window::configureDeviceUi(){
    const bool master=currentModel=="mx-master-4";
    mouseArt->setMaster(master);deviceTitle->setText(master?"Thiết lập MX Master 4":"Thiết lập Lift");
    const int old=gestureButton->currentData().toInt();const QSignalBlocker block(gestureButton);gestureButton->clear();
    for(int cid:master?QVector<int>{0x53,0x56,0x52,0xc3,0xc4,0x1a0}:QVector<int>{0x53,0x56,0x52,0xfd}){
        bool raw=selected.path.isEmpty();for(const auto &c:selected.controls)if(c.cid==cid && (c.flags&0x130)==0x130)raw=true;
        gestureButton->addItem(Hidpp::controlName(cid),cid);
        if(auto *items=qobject_cast<QStandardItemModel *>(gestureButton->model()))items->item(gestureButton->count()-1)->setEnabled(raw);
    }
    const int index=gestureButton->findData(old);if(index>=0)gestureButton->setCurrentIndex(index);
    const int low=master?200:400, high=master?8000:4000;
    if(selected.supportedDpi.isEmpty()){dpi->setRange(low,high);dpi->setSingleStep(master?50:100);}else{dpi->setRange(selected.supportedDpi.first(),selected.supportedDpi.last());if(selected.supportedDpi.size()>1)dpi->setSingleStep(selected.supportedDpi[1]-selected.supportedDpi[0]);}
}
void Window::populate(const Profile &values){
    for(int index=0;index<ringChoices.size();++index){const auto action=values.ringActions.value(index);const bool custom=action.startsWith("Shortcut:");ringChoices[index]->setCurrentIndex(ringChoices[index]->findData(custom?"Keyboard shortcut":action));ringShortcuts[index]->setText(custom?action.mid(9):QString());ringShortcuts[index]->setVisible(custom);}
    dpi->setValue(values.dpi);
    gestureEnabled->setChecked(values.gestures);gesturePanel->setEnabled(values.gestures);
    gestureButton->setCurrentIndex(gestureButton->findData(values.gestureButton));gestureThreshold->setValue(values.gestureThreshold);
    gestureUp->setText(values.gestureUp);gestureDown->setText(values.gestureDown);gestureLeft->setText(values.gestureLeft);gestureRight->setText(values.gestureRight);
    auto fill=[](QComboBox *choice,QLineEdit *field,const QString &action){
        const bool shortcut=action.startsWith("Shortcut:");choice->setCurrentText(shortcut?"Keyboard shortcut":action);
        field->setText(shortcut?action.mid(9):QString());field->setVisible(shortcut);
    };
    for(auto it=extraActions.cbegin();it!=extraActions.cend();++it)fill(it.value(),extraShortcuts.value(it.key()),values.extraButtons.value(it.key(),"Native"));
    fill(back,backShortcut,values.back);fill(forward,forwardShortcut,values.forward);fill(middle,middleShortcut,values.middle);fill(top,topShortcut,values.top);refreshCallouts();
}
bool Window::readForm(Profile &next,QString &error)const{
    next.model=currentModel;next.ringActions.clear();for(int index=0;index<ringChoices.size();++index){const auto action=ringChoices[index]->currentData().toString();next.ringActions.append(action=="Keyboard shortcut"?"Shortcut:"+ringShortcuts[index]->text().trimmed():action);}
    next.dpi=dpi->value();next.gestures=gestureEnabled->isChecked();next.gestureButton=gestureButton->currentData().toInt();next.gestureThreshold=gestureThreshold->value();
    next.gestureUp=gestureUp->text().trimmed();next.gestureDown=gestureDown->text().trimmed();next.gestureLeft=gestureLeft->text().trimmed();next.gestureRight=gestureRight->text().trimmed();
    auto action=[](QComboBox *choice,QLineEdit *field){return choice->currentText()=="Keyboard shortcut"?"Shortcut:"+field->text().trimmed():choice->currentText();};
    next.back=action(back,backShortcut);next.forward=action(forward,forwardShortcut);next.middle=action(middle,middleShortcut);next.top=action(top,topShortcut);
    if(currentModel=="mx-master-4"){next.top="Native DPI";for(auto it=extraActions.cbegin();it!=extraActions.cend();++it)next.extraButtons.insert(it.key(),action(it.value(),extraShortcuts.value(it.key())));}
    return next.valid(error);
}
void Window::refresh(bool quiet){
    if(probing || buttonSession->isRunning())return;
    if(quiet && (quitting || autoSwitchArmed || liveApplyPending))return;
    const auto args=QCoreApplication::arguments();
    if(!liveApplyPending && !switchPending && !diagnosticMode->isChecked() && !args.contains("--no-hardware") && !args.contains("--smoke-test") && !args.contains("--screenshot")){
        const auto state=Background::request({{"command","status"}},150);
        if(state["ok"].toBool() && state["running"].toBool()){
            selected=Background::deviceFromJson(state["device"].toObject());if(selected.model()!=currentModel)loadModel(selected.model());configureDeviceUi();startupAttempted=true;autoSwitchArmed=state["automatic"].toBool();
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
        QVector<Hidpp::Device> supported;for(const auto &d:result.devices)if(d.isSupported())supported.append(d);
        if(!QSettings().contains("selectedModel") && supported.size()==1 && supported.first().model()!=currentModel && !liveApplyPending && !switchPending)loadModel(supported.first().model());
        for(const auto &d:result.devices){
            if(d.isSupported() && d.model()==currentModel){selected=d;++lifts;}
            lines.append(d.name+" · HID++ "+d.protocol);
            lines.append(d.isSupported()?"Chuột được hỗ trợ.":"Mẫu chuột chưa được hỗ trợ.");
            lines.append(d.batteryPercent<0?(d.batteryLevel.isEmpty()?"Pin: chưa đọc được":"Pin: "+d.batteryLevel):QString("Pin: %1%").arg(d.batteryPercent));
            lines.append(d.dpi<0?"DPI: chưa đọc được":QString("DPI hiện tại: %1").arg(d.dpi));
        }
        if(lines.isEmpty()) {
            const auto errors=result.diagnostics.join("\n");
            if(errors.contains("Permission denied"))lines.append("Chưa có quyền truy cập Lift/đầu thu. Bluetooth cần quy tắc quyền riêng; xem phần cấp quyền trong README, rồi kết nối lại và quét lại.");
            else if(errors.contains("No such file"))lines.append("Không truy cập được thiết bị HID trong môi trường hiện tại. Hãy chạy ứng dụng trên máy Ubuntu.");
            else lines.append("Chưa nhận được phản hồi từ chuột. Thử di chuyển chuột và quét lại.");
        }
        if(lifts!=1)selected=Hidpp::Device{};
        if(lifts>1)lines.append("Có nhiều chuột cùng mẫu. Chỉ kết nối một chuột mẫu này để cấu hình.");
        else if(lifts==0 && !supported.isEmpty())lines.append("Chọn đúng mẫu chuột ở danh sách THIẾT BỊ.");
        if(!selected.supportedDpi.isEmpty()) {
            const int low=selected.supportedDpi.first(), high=selected.supportedDpi.last();
            if(low<=high)dpi->setRange(low,high);
            apply->setToolTip("Chỉ áp dụng DPI; chức năng nút chưa áp dụng.");
        }
        const bool keepCached=quiet && result.devices.isEmpty() && !previous.path.isEmpty() && QFileInfo::exists(previous.path);
        if(keepCached)selected=previous;
        else {devices->setText(lines.join("\n"));devices->setToolTip(result.diagnostics.join("\n"));}
        scan->setText("Quét lại thiết bị");probing=false;quietProbe=false;configureDeviceUi();updateControls();if(liveApplyPending)finishLiveApply();else if(autoSwitchArmed && switchPending){if(!switchTimer->isActive())applyPendingProfile();}else maybeApplySaved();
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
    if(ringPreview)ringPreview->close();
    actionEditor->hide();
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
        if(result.success)status->setText(QString("Đã xác nhận DPI trên chuột: %1.").arg(result.dpi));else showFailure(result.error,UserNotice::Operation::Dpi,false);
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
    const auto scope=profileScope->currentData().toString();
    sessionConfigSaved=scope.isEmpty()?(savedProfileValid && profile.toJson()==next.toJson()):(appProfiles.profiles.contains(scope) && appProfiles.profiles.value(scope).toJson()==next.toJson());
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
    if(!persistProfile(next,id,error)){showFailure(error,UserNotice::Operation::Save,false,true);return;}
    if(selected.path.isEmpty())status->setText("Đã lưu cấu hình. Chưa có chuột kết nối để áp dụng.");
    else if(Buttons::mappings(next,diagnosticMode->isChecked()).isEmpty() && !perApp->isChecked())status->setText("Đã lưu. Các nút đang dùng chức năng gốc.");
    else toggleButtons();
}
bool Window::persistProfile(const Profile &next,const QString &scope,QString &error){
    QSettings().setValue("selectedModel",currentModel);
    if(scope.isEmpty()){
        if(!next.save(profilePath(),error))return false;profile=next;savedProfileValid=true;
    }else{
        auto value=next;value.dpi=profile.dpi;auto changed=appProfiles;changed.profiles[scope]=value;
        if(!changed.save(catalogPath(),error))return false;appProfiles=changed;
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
    if(selected.path.isEmpty()){status->setText("Chờ chuột để chuyển profile.");return;}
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
    deviceChoice->setEnabled(editable && !probing && !running && !autoSwitchArmed);
    saveButton->setEnabled(editable && !probing);if(auto *editorSave=actionEditor->findChild<QPushButton *>("editorSave"))editorSave->setEnabled(editable && !probing);resetButton->setEnabled(editable);
    diagnosticMode->setEnabled(manageProfiles);gestureEnabled->setEnabled(editable);gesturePanel->setEnabled(editable && gestureEnabled->isChecked());
    for(auto *choice:{back,forward,middle,top})choice->setEnabled(editable);
    ringPanel->setEnabled(editable);
    for(auto *field:{backShortcut,forwardShortcut,middleShortcut,topShortcut})field->setEnabled(editable);
    bool hasTop=false;for(const auto &control:selected.controls)if(control.cid==0xfd && (control.flags&0x30)==0x30)hasTop=true;
    top->setToolTip("Native DPI giữ chức năng gốc. Chọn Keyboard shortcut để gán phím tắt.");
    if(!selected.path.isEmpty() && !hasTop){top->setEnabled(false);topShortcut->setEnabled(false);top->setToolTip("Thiết bị đang kết nối không công bố nút DPI có thể gán lại.");}
    for(auto it=extraActions.cbegin();it!=extraActions.cend();++it){
        bool available=selected.path.isEmpty();for(const auto &control:selected.controls)if(control.cid==it.key() && (control.flags&0x30)==0x30)available=true;
        it.value()->setEnabled(editable && available);extraShortcuts.value(it.key())->setEnabled(editable && available);
    }
    const QMap<int,QComboBox *> pinTargets{{0x52,middle},{0x53,back},{0x56,forward},{0xfd,top},{0xc3,extraActions.value(0xc3)},{0xc4,extraActions.value(0xc4)},{0x1a0,extraActions.value(0x1a0)}};
    for(auto it=pinTargets.cbegin();it!=pinTargets.cend();++it)if(auto *pin=mouseArt->findChild<QToolButton *>(QString("mousePin_%1").arg(it.key())))pin->setEnabled(it.value() && it.value()->isEnabled());
    for(auto it=pinTargets.cbegin();it!=pinTargets.cend();++it)if(auto *label=mouseArt->findChild<QToolButton *>(QString("mouseLabel_%1").arg(it.key())))label->setEnabled(it.value() && it.value()->isEnabled());
    dpi->setEnabled(manageProfiles && defaultScope);apply->setEnabled(manageProfiles && !probing && defaultScope && !selected.path.isEmpty() && !selected.supportedDpi.isEmpty());
    scan->setEnabled(!probing && !running && !liveApplyPending);
    perApp->setEnabled(!probing && !liveApplyPending && (!running || autoSwitchArmed));
    buttonToggle->setVisible(running || autoSwitchArmed || liveApplyPending || diagnosticMode->isChecked());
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
    if(selected.path.isEmpty())error="Chưa thấy chuột. Di chuyển chuột rồi bật gán nút để thử lại.";
    else if(!liveApplyUnitId.isEmpty() && selected.unitId!=liveApplyUnitId)error="Thiết bị đã thay đổi. Quét lại chuột rồi thử áp dụng.";
    else if(resumeAuto && !focusMonitor->isAvailable())error="Tiện ích GNOME mất kết nối. Chưa áp dụng profile mới.";
    else {
        try{const auto mapping=Buttons::mappings(next,resumeAuto || diagnosticMode->isChecked());if(!mapping.isEmpty())Buttons::validatePlan(selected,mapping,next.gestures?next.gestureButton:0);}
        catch(const std::exception &e){error=QString::fromUtf8(e.what());}
    }
    if(!error.isEmpty()){showFailure(error,UserNotice::Operation::Buttons,false,true);updateControls();return;}
    if(!persistProfile(next,scope,error)){showFailure(error,UserNotice::Operation::Save,false,true);updateControls();return;}
    if(resumeAuto){
        if(scope.isEmpty())sessionBase=next;
        autoSwitchArmed=true;pendingAppId=focusMonitor->appId();switchPending=true;applyPendingProfile();
    }else if(!Buttons::mappings(next,diagnosticMode->isChecked()).isEmpty())startButtons(next);
    else status->setText("Đã lưu và áp dụng chức năng gốc cho các nút.");
    updateControls();
}
