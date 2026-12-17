#pragma once
#include <QMap>
#include <QSet>
#include <QByteArray>
#include <functional>
#include "profile.h"
namespace Hidpp { struct Device; }
namespace Buttons {
using Emit = std::function<void(int, bool)>;
using Mapping = QMap<int,QVector<int>>;
Mapping mappings(const Profile &profile,bool includeNative=false);
void validatePlan(const Hidpp::Device &device, const Mapping &mapping,int gestureButton=0);
bool decode(const QByteArray &report, int slot, int feature, QSet<int> &pressed);
class Router {
    Mapping mapping;
    QSet<int> down;
    Emit output;
public:
    Router(Mapping keys, Emit emitEvent);
    void update(const QSet<int> &pressed);
    void releaseAll();
    void pulse(const QVector<int> &keys);
};
QString checkInput();
}
