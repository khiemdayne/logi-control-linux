#include "user_notice.h"
#include <iostream>
#include <stdexcept>
static void check(bool value,const char *why){if(!value)throw std::runtime_error(why);}
int main(){try{
    using namespace UserNotice;
    const QString raw="Gán nút đã dừng: Button is managed by another configuration; restore it first";
    const auto conflict=explain(raw,Operation::Buttons);
    check(conflict.title.contains("chưa sẵn sàng") && conflict.reason.contains("chưa xác định") && conflict.action.contains("Tắt/bật") && conflict.details==raw,"conflict hides uncertainty or loses raw details");
    auto f=explain(raw+"; restore button 196: HID++ timeout",Operation::Buttons);check(f.title.contains("khôi phục") && f.action.contains("Tắt rồi bật"),"failed restore misclassified as generic timeout");
    f=explain("HID++ timeout slot=2 feature=0 function=1",Operation::Buttons);check(f.title.contains("chưa phản hồi") && f.action.contains("Quét lại"),"timeout not actionable");
    f=explain("Cannot open /dev/uinput: Permission denied",Operation::Buttons);check(f.reason.contains("bàn phím/chuột ảo") && f.action.contains("uinput"),"uinput permission mixed with hidraw");
    f=explain("/dev/hidraw2: Permission denied",Operation::Buttons);check(f.title.contains("quyền") && f.action.contains("Bluetooth"),"hardware permission unclear");
    f=explain("DPI written but read-back failed",Operation::Dpi);check(f.title.contains("Chưa xác nhận") && f.action.contains("đọc DPI thực tế"),"uncertain write suggests blind retry");
    f=explain("Another Lift Control operation is running",Operation::Buttons);check(f.reason.contains("giữ thiết bị"),"busy not explained");
    f=explain("Dịch vụ nền: QLocalSocket::connectToServer: Connection refused",Operation::Buttons);check(f.stateUnknown && f.reason.contains("có thể vẫn đang chạy"),"IPC failure claims service stopped");
    f=explain("Permission denied",Operation::Save);check(f.title.contains("lưu") && !f.action.contains("Bluetooth"),"file permission reported as mouse permission");
    f=explain("Dịch vụ phiên bản cũ đang gán nút",Operation::Buttons);check(f.stateUnknown && f.title.contains("bản cũ"),"old service confused with lost connection");
    f=explain("Write virtual key: No such device",Operation::Buttons);check(f.reason.contains("thiết bị nhập ảo"),"virtual input failure mistaken for mouse disconnect");
    f=explain("Unexpected <error> & unknown",Operation::Buttons);check(f.reason.contains("chưa phân loại") && f.details=="Unexpected <error> & unknown","unknown error hidden or fabricated");
    return 0;
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}}
