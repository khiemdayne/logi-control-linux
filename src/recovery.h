#pragma once
#include "hidpp.h"
namespace Recovery {
struct Hooks {
    std::function<Hidpp::SessionResult(const Hidpp::Device &)> run;
    std::function<Hidpp::ProbeResult()> probe;
    std::function<Hidpp::ApplyResult(const Hidpp::Device &,int)> applyDpi;
    std::function<bool(int)> wait; // returns false when cancellation is requested
    std::function<void(int)> waiting;
};
int findUnique(const Hidpp::ProbeResult &probe,const QString &unitId);
QString supervise(Hidpp::Device initial,const Profile &profile,const std::atomic_bool &stop,const Hooks &hooks);
}
