#pragma once
#include "profile.h"
#include <QVector>
#include <QByteArray>
namespace Gestures {
bool decodeMotion(const QByteArray &report,int slot,int feature,int &dx,int &dy);
struct Action { bool triggered=false; QVector<int> keys; };
class Recognizer {
    bool held=false, moved=false;
    qint64 x=0,y=0;
    int threshold;
    int direction=-1;
    QVector<QVector<int>> directions;
    QVector<int> tap;
public:
    Recognizer(const Profile &profile,const QVector<int> &tapKeys);
    Action button(bool down);
    void motion(int dx,int dy);
    void cancel();
};
}
