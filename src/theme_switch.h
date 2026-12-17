#pragma once
#include <QAbstractButton>
class QPropertyAnimation;
class ThemeSwitch : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(qreal progress READ progress WRITE setProgress)
    qreal position=0;
    int requestedState=-1;
    QPropertyAnimation *animation;
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void nextCheckState() override;
public:
    explicit ThemeSwitch(QWidget *parent=nullptr);
    QSize sizeHint() const override{return {220,44};}
    qreal progress()const{return position;}
    void setProgress(qreal value){position=value;update();}
};
