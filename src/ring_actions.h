#pragma once
#include <QStringList>
#include <QVector>
#include <QMutex>
namespace Ring {
QStringList defaults();
QStringList choices();
QString label(const QString &action);
bool valid(const QStringList &actions,QString &error);
QVector<int> keys(const QString &action);
class PendingActions {
    QMutex mutex;
    bool active=false;
    QVector<QVector<int>> queue;
public:
    void begin(){QMutexLocker guard(&mutex);queue.clear();active=true;}
    void end(){QMutexLocker guard(&mutex);active=false;queue.clear();}
    bool enqueue(const QVector<int> &keys){QMutexLocker guard(&mutex);if(!active || keys.isEmpty() || queue.size()>=16)return false;queue.append(keys);return true;}
    QVector<QVector<int>> take(){QMutexLocker guard(&mutex);if(!active)return {};auto result=queue;queue.clear();return result;}
};
class Trigger {
    bool held=false;
public:
    bool update(bool down){const bool released=held && !down;held=down;return released;}
};
}
