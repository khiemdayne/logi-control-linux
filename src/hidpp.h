#pragma once
#include <QByteArray>
#include <QStringList>
#include <QVector>
#include <QMap>
#include <functional>
#include <atomic>
#include <QJsonObject>
#include <stdexcept>
#include "profile.h"

namespace Hidpp {
class ConnectionError : public std::runtime_error { public: using std::runtime_error::runtime_error; };
class TimeoutError : public ConnectionError { public: using ConnectionError::ConnectionError; };
// The transport exchanges one HID++ request. Tests supply a scripted transport.
using Exchange = std::function<QByteArray(quint8, quint8, quint8, const QByteArray &)>;
struct Control {
    int cid=0, task=0, flags=0, group=0, groupMask=0;
    int reporting=0, mappedTo=0;
};
struct Device {
    QString path, name, protocol, batteryLevel, unitId;
    quint8 slot = 0;
    int batteryPercent = -1;
    int dpi = -1;
    int dpiFeature = 0;
    QVector<int> supportedDpi;
    int controlsFeature=0;
    QVector<Control> controls;
    bool isLift() const;
    bool isMxMaster4() const;
    bool isSupported() const;
    QString model() const;
};
struct ProbeResult { QVector<Device> devices; QStringList diagnostics; bool accessDenied=false, busy=false; };
QByteArray makeReport(quint8 slot, quint8 feature, quint8 function, const QByteArray &parameters, quint8 softwareId);
// 0 = unrelated/notification, 1 = reply, -1 = protocol error.
bool hasLongOutputReport(const QByteArray &descriptor);
int matchReply(const QByteArray &request, const QByteArray &reply);
Device inspect(const Exchange &exchange, quint8 slot);
QVector<int> parseDpiList(const QByteArray &payload);
int writeDpi(const Exchange &exchange, quint8 slot, int value, const QString &expectedUnit = {});
struct ApplyResult { bool success = false; int dpi = -1; QString error; };
ApplyResult applyDpi(const Device &device, int value);
struct SessionResult { qint64 activeMs=0; QString error; bool reconnectable=false, wasActive=false, restoreComplete=true; Device device; };
SessionResult runButtons(const Device &device, const Profile &profile, const std::atomic_bool &stop, const std::function<void()> &ready, const std::function<void(const QString &)> &diagnostic = {}, bool includeNative=false,const std::function<void()> &ringRequest={},const std::function<QVector<QVector<int>>()> &pendingActions={});
bool checkButtonSession(const Exchange &exchange,int slot,int feature,const QMap<int,QVector<int>> &mapping,int rawButton,const std::atomic_bool &stop);
void setDiverted(const Exchange &exchange, int slot, int feature, int cid, bool enabled, bool rawXY=false);
QJsonObject verifyDevice(const Device &device);
QJsonObject verifyControlProtocol(const Exchange &exchange,int slot,int feature,int cid);
QString controlName(int cid);
ProbeResult probe();
}
