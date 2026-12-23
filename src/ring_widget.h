#pragma once
#include <QWidget>
#include <QStringList>
#include <functional>
class RingWidget : public QWidget {
    QStringList actions;
    QString hovered;
    bool finished=false,hadActivation=false;
    bool event(QEvent *event)override;
    void mousePressEvent(QMouseEvent *event)override;
    bool eventFilter(QObject *object,QEvent *event)override;
    void finish(int index);
protected:
    void paintEvent(QPaintEvent *)override;
    void keyPressEvent(QKeyEvent *event)override;
public:
    explicit RingWidget(const QStringList &actions,QWidget *parent=nullptr);
    std::function<void(int)> selected;
    void open();
};
