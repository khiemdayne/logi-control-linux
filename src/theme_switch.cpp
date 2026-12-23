#include "theme_switch.h"
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QMouseEvent>
#include <QtMath>
ThemeSwitch::ThemeSwitch(QWidget *parent):QAbstractButton(parent){
    setCheckable(true);setFocusPolicy(Qt::StrongFocus);setCursor(Qt::PointingHandCursor);setFixedHeight(44);
    setAccessibleName("Giao diện sáng tối");setAccessibleDescription("Chọn Sáng hoặc Tối. Phím cách để chuyển chế độ.");
    animation=new QPropertyAnimation(this,"progress",this);animation->setDuration(160);animation->setEasingCurve(QEasingCurve::InOutCubic);
    connect(this,&QAbstractButton::toggled,this,[this](bool dark){animation->stop();if(!isVisible()){setProgress(dark?1:0);return;}animation->setStartValue(position);animation->setEndValue(dark?1:0);animation->start();});
}
void ThemeSwitch::nextCheckState(){setChecked(requestedState<0?!isChecked():requestedState!=0);}
void ThemeSwitch::mouseReleaseEvent(QMouseEvent *event){requestedState=event->pos().x()>=width()/2?1:0;QAbstractButton::mouseReleaseEvent(event);requestedState=-1;}
void ThemeSwitch::paintEvent(QPaintEvent *){
    QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
    const bool dark=isChecked();const QRectF track(1,1,width()-2,height()-2);const qreal half=(width()-8)/2.0;
    p.setPen(QPen(dark?QColor("#414b5e"):QColor("#d7e0e8"),1));p.setBrush(dark?QColor("#222936"):QColor("#e8eef2"));p.drawRoundedRect(track,21,21);
    p.setBrush(dark?QColor("#473b65"):QColor("#ffffff"));p.setPen(Qt::NoPen);p.drawRoundedRect(QRectF(4+half*position,4,half,36),18,18);
    for(int i=0;i<2;++i){
        const bool active=i==(dark?1:0);const auto color=active?(dark?QColor("#e7dfff"):QColor("#6552cc")):(dark?QColor("#a0adbf"):QColor("#617185"));
        const qreal left=4+i*half;const QPointF center(left+22,22);p.setPen(QPen(color,1.6));p.setBrush(Qt::NoBrush);
        if(i==0){p.drawEllipse(center,4.3,4.3);for(int ray=0;ray<8;++ray){const qreal angle=ray*M_PI/4;p.drawLine(center+QPointF(qCos(angle)*7,qSin(angle)*7),center+QPointF(qCos(angle)*9,qSin(angle)*9));}}
        else {QPainterPath outer,cut;outer.addEllipse(QRectF(center.x()-8,center.y()-8,16,16));cut.addEllipse(QRectF(center.x()-2,center.y()-11,16,16));p.setPen(Qt::NoPen);p.setBrush(color);p.drawPath(outer.subtracted(cut));}
        auto font=p.font();font.setBold(active);p.setFont(font);p.setPen(color);p.drawText(QRectF(left+36,0,half-40,height()),Qt::AlignVCenter|Qt::AlignLeft,i==0?"Sáng":"Tối");
    }
    if(hasFocus()){p.setBrush(Qt::NoBrush);p.setPen(QPen(palette().highlight().color(),1.5,Qt::DashLine));p.drawRoundedRect(track.adjusted(2,2,-2,-2),19,19);}
}
