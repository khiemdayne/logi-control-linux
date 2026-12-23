#include "ring_widget.h"
#include "ring_actions.h"
#include <QToolButton>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QCursor>
#include <QGuiApplication>
#include <QScreen>
#include <QEvent>
#include <QStyle>
#include <QtMath>
namespace {
QIcon actionIcon(const QString &action){
    QPixmap image(40,40);image.fill(Qt::transparent);QPainter p(&image);p.setRenderHint(QPainter::Antialiasing);p.setPen(QPen(QColor("#302746"),2.2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);
    if(action=="Files"){QPainterPath path;path.moveTo(5,12);path.lineTo(16,12);path.lineTo(20,16);path.lineTo(35,16);path.lineTo(35,32);path.lineTo(5,32);path.closeSubpath();p.drawPath(path);}
    else if(action=="Overview"){for(int x:{7,23})for(int y:{7,23})p.drawRoundedRect(QRectF(x,y,10,10),2,2);}
    else if(action=="Show desktop"){p.drawRoundedRect(QRectF(5,7,30,22),3,3);p.drawLine(20,29,20,34);p.drawLine(13,34,27,34);}
    else if(action=="Copy"){p.drawRoundedRect(QRectF(6,6,20,24),2,2);p.setBrush(QColor("#f9f7ff"));p.drawRoundedRect(QRectF(14,12,20,24),2,2);}
    else if(action=="Paste"){p.drawRoundedRect(QRectF(8,9,24,27),2,2);p.setBrush(QColor("#f9f7ff"));p.drawRoundedRect(QRectF(14,5,12,8),2,2);p.drawLine(14,21,26,21);p.drawLine(14,27,23,27);}
    else if(action=="Screenshot"){p.drawRoundedRect(QRectF(4,11,32,23),4,4);p.drawEllipse(QPointF(20,22),7,7);p.drawLine(11,10,14,6);p.drawLine(14,6,25,6);p.drawLine(25,6,29,10);}
    else if(action=="Play / Pause"){QPainterPath triangle;triangle.moveTo(13,8);triangle.lineTo(31,20);triangle.lineTo(13,32);triangle.closeSubpath();p.drawPath(triangle);}
    else if(action=="Undo" || action=="Redo"){if(action=="Redo"){p.translate(40,0);p.scale(-1,1);}p.drawArc(QRectF(10,10,24,24),-45*16,230*16);p.drawLine(8,11,8,22);p.drawLine(8,22,19,22);}
    else if(action=="Disabled"){p.drawLine(11,11,29,29);p.drawLine(29,11,11,29);}
    else {p.drawRoundedRect(QRectF(3,10,34,23),3,3);for(int x:{9,16,23,30})for(int y:{17,23})p.drawPoint(x,y);p.drawLine(12,28,28,28);}
    return QIcon(image);
}
}
RingWidget::RingWidget(const QStringList &values,QWidget *parent):QWidget(parent,Qt::Window|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint),actions(values.size()==8?values:Ring::defaults()){
    setObjectName("actionsRing");setWindowTitle("Logi Actions Ring");setFixedSize(440,440);setAttribute(Qt::WA_TranslucentBackground);setFocusPolicy(Qt::StrongFocus);

    for(int i=0;i<8;++i){const auto angle=(-90+i*45)*M_PI/180;auto *button=new QToolButton(this);button->setObjectName(QString("ringSlot_%1").arg(i));button->setProperty("ringIndex",i);button->installEventFilter(this);button->setGeometry(qRound(220+137*qCos(angle)-35),qRound(220+137*qSin(angle)-35),70,70);button->setIcon(actionIcon(actions.value(i)));button->setIconSize({28,28});button->setToolTip(Ring::label(actions.value(i)));button->setAccessibleName(Ring::label(actions.value(i)));button->setCursor(Qt::PointingHandCursor);button->setStyleSheet("QToolButton {background:rgba(249,247,255,245);border:1px solid #d8d0f6;border-radius:35px;} QToolButton:hover,QToolButton:focus {background:#d9cfff;border:2px solid #7455da;}");connect(button,&QToolButton::clicked,this,[this,i]{finish(i);});connect(button,&QToolButton::pressed,this,[this,i]{hovered=Ring::label(actions.value(i));update();});}
    auto *cancel=new QToolButton(this);cancel->setObjectName("ringCancel");cancel->setGeometry(192,192,56,56);cancel->setText("×");cancel->setAccessibleName("Hủy Actions Ring");cancel->setCursor(Qt::PointingHandCursor);cancel->setStyleSheet("QToolButton {background:#7151d8;color:white;border:0;border-radius:28px;font-size:26px;} QToolButton:hover {background:#5437b4;}");connect(cancel,&QToolButton::clicked,this,[this]{finish(-1);});
}
bool RingWidget::event(QEvent *event){if(event->type()==QEvent::WindowActivate)hadActivation=true;if(event->type()==QEvent::WindowDeactivate && hadActivation && isVisible())finish(-1);return QWidget::event(event);}
void RingWidget::mousePressEvent(QMouseEvent *){finish(-1);}
void RingWidget::finish(int index){if(finished)return;finished=true;hide();if(selected)selected(index);}
bool RingWidget::eventFilter(QObject *object,QEvent *event){if(event->type()==QEvent::Enter && object->property("ringIndex").isValid()){hovered=Ring::label(actions.value(object->property("ringIndex").toInt()));update();}return QWidget::eventFilter(object,event);}
void RingWidget::open(){
    finished=false;hadActivation=false;
    const auto cursor=QCursor::pos();auto *screen=QGuiApplication::screenAt(cursor);if(!screen)screen=QGuiApplication::primaryScreen();
    if(screen){const auto area=screen->availableGeometry();QPoint point=area.center()-rect().center();if(QGuiApplication::platformName()=="xcb")point=cursor-rect().center();point.setX(qBound(area.left(),point.x(),qMax(area.left(),area.right()-width()+1)));point.setY(qBound(area.top(),point.y(),qMax(area.top(),area.bottom()-height()+1)));move(point);}
    show();raise();activateWindow();setFocus();
}
void RingWidget::paintEvent(QPaintEvent *){
    QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.setPen(Qt::NoPen);p.setBrush(QColor(35,27,60,35));p.drawEllipse(QPointF(220,220),171,171);p.setBrush(QColor(246,242,255,235));p.drawEllipse(QPointF(220,220),89,89);p.setPen(QColor("#36274e"));auto font=p.font();font.setPixelSize(12);p.setFont(font);p.drawText(QRectF(147,252,146,37),Qt::AlignCenter|Qt::TextWordWrap,hovered.isEmpty()?"Chọn một thao tác":hovered);
}
void RingWidget::keyPressEvent(QKeyEvent *event){if(event->key()==Qt::Key_Escape){finish(-1);return;}if(event->key()>=Qt::Key_1 && event->key()<=Qt::Key_8){finish(event->key()-Qt::Key_1);return;}QWidget::keyPressEvent(event);}
