#include "recovery.h"
namespace Recovery {
int findUnique(const Hidpp::ProbeResult &probe,const QString &unitId){
    if(unitId.isEmpty())return -1;
    int found=-1;
    for(int i=0;i<probe.devices.size();++i)if(probe.devices[i].isSupported() && probe.devices[i].unitId==unitId){if(found>=0)return -2;found=i;}
    return found;
}
QString supervise(Hidpp::Device initial,const Profile &profile,const std::atomic_bool &stop,const Hooks &hooks){
    QString identity=initial.unitId;
    bool wasActive=false;int used=0;
    QString pendingRestoreError;
    const auto finish=[&](const QString &error){
        if(pendingRestoreError.isEmpty() || error.contains(pendingRestoreError))return error;
        return error.isEmpty()?pendingRestoreError:error+"; "+pendingRestoreError;
    };
    const QVector<int> delays{1000,2000,4000,8000,16000,30000};
    while(!stop){
        const auto result=hooks.run(initial);
        // A stable recovered session gets a fresh budget; rapid failure loops stay bounded.
        if(result.wasActive && result.activeMs>=60000)used=0;
        if(result.wasActive)pendingRestoreError.clear();
        if(!result.restoreComplete)pendingRestoreError="Chưa xác nhận khôi phục nút: "+result.error;
        if(stop || result.error.isEmpty())return finish(result.error);
        wasActive=wasActive || result.wasActive;
        if(identity.isEmpty())identity=result.device.unitId;
        if(!result.reconnectable || !wasActive)return finish(result.error);
        if(identity.isEmpty())return finish(result.error+"; không có định danh ổn định để tự kết nối lại");
        bool found=false;
        while(used<delays.size() && !stop){
            hooks.waiting(used+1);
            if(!hooks.wait(delays[used++]) || stop)return finish({});
            const auto probe=hooks.probe();
            if(stop)return finish({});
            const int index=findUnique(probe,identity);
            if(index==-2)return finish("Nhiều thiết bị có cùng định danh; đã dừng tự phục hồi");
            if(index>=0){
                auto candidate=probe.devices[index];
                if(candidate.dpi!=profile.dpi){
                    if(!candidate.supportedDpi.contains(profile.dpi))return finish("DPI của phiên không được thiết bị hỗ trợ sau khi kết nối lại");
                    const auto applied=hooks.applyDpi(candidate,profile.dpi);
                    if(!applied.success || applied.dpi!=profile.dpi)return finish("Không xác nhận được DPI khi phục hồi: "+applied.error);
                    candidate.dpi=applied.dpi;
                }
                if(stop)return finish({});
                initial=candidate;found=true;break;
            }
            if(probe.accessDenied)return finish("Thiếu quyền truy cập thiết bị; đã dừng tự phục hồi");
            if(probe.busy)return finish("Thiết bị đang được phiên khác quản lý; đã dừng tự phục hồi");
        }
        if(!found)return finish(stop?QString():"Đã hết 6 lần chờ kết nối lại. Di chuyển chuột rồi bật gán nút để thử lại.");
    }
    return finish({});
}
}
