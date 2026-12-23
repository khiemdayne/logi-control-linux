#include "user_notice.h"
namespace UserNotice {
Failure explain(const QString &raw,Operation operation){
    Failure f;f.details=raw;
    f.title=operation==Operation::Dpi?"Chưa áp dụng được DPI":operation==Operation::Service?"Chưa kết nối được dịch vụ nền":operation==Operation::Diagnostic?"Kiểm tra nút chưa hoàn tất":"Gán nút chưa hoạt động";
    if(operation==Operation::Ring){f.stateUnknown=true;f.title="Chưa mở được Actions Ring";f.reason="Dịch vụ chưa hiển thị được menu trên màn hình. Thông báo này không có nghĩa các nút khác đã ngừng hoạt động.";f.action="Thử Xem thử Actions Ring trong phần cấu hình Haptic. Nếu menu vẫn không hiện, xem Chi tiết kỹ thuật để kiểm tra kết nối phiên đồ họa.";return f;}
    if(operation==Operation::Save){f.title="Chưa lưu được cấu hình";f.reason="App không ghi được tệp cấu hình nên chưa bắt đầu áp dụng thay đổi.";f.action="Kiểm tra dung lượng trống và quyền ghi thư mục cấu hình; mở Chi tiết kỹ thuật để xem tệp hoặc lỗi cụ thể.";return f;}
    const auto has=[&](const char *text){return raw.contains(QString::fromUtf8(text),Qt::CaseInsensitive);};
    if(has("restore button") || has("Chưa xác nhận khôi phục") || has("release:")){
        f.title="Chưa khôi phục xong nút chuột";
        f.reason="Có lỗi khi trả nút về chức năng ban đầu. Một số nút có thể vẫn còn trạng thái gán của phiên vừa dừng.";
        f.action="Tắt rồi bật lại chuột, di chuyển chuột, bấm Quét lại thiết bị rồi Lưu và áp dụng.";
    }else if(has("Button is managed") || has("Button is already diverted") || has("Button is already remapped") || has("changed externally")){
        f.title="Nút chưa sẵn sàng để gán lại";
        f.reason="Nút đang bị chuyển sang xử lý bằng phần mềm. Có thể phiên trước chưa khôi phục xong, hoặc ứng dụng khác đang quản lý; app chưa xác định được bên nào.";
        f.action="Dừng gán nút trong ứng dụng khác nếu có. Tắt/bật lại chuột, sau đó Quét lại thiết bị và Lưu và áp dụng.";
    }else if(has("DPI read-back") || has("DPI written") || has("Không xác nhận được DPI")){
        f.title="Chưa xác nhận được DPI trên chuột";
        f.reason="Thao tác ghi DPI chưa được xác nhận bằng kết quả đọc lại. Không thể coi mức DPI mới đã áp dụng thành công.";
        f.action="Đánh thức chuột và Quét lại thiết bị để đọc DPI thực tế trước khi áp dụng tiếp.";
    }else if(has("/dev/uinput")){
        f.reason="App chưa tạo được bàn phím/chuột ảo để phát phím tắt. Nếu chi tiết báo Permission denied, tài khoản chưa có quyền uinput.";
        f.action="Kiểm tra mục cấp quyền uinput trong README, sau đó bật lại gán nút. Không cần chạy toàn bộ app bằng sudo.";
    }else if(has("Permission denied") || has("Thiếu quyền") || has("Access denied")){
        f.title="Chưa có quyền truy cập thiết bị";
        f.reason="Ubuntu từ chối quyền truy cập cần thiết để điều khiển chuột.";
        f.action="Cấp quyền theo loại kết nối USB hoặc Bluetooth trong README, ngắt/kết nối lại chuột rồi Quét lại thiết bị.";
    }else if(has("Another ") || has("busy") || has("phiên khác") || has("đang chạy; dừng phiên")){
        f.title="Thiết bị đang có phiên xử lý khác";
        f.reason="Một thao tác hoặc phiên gán nút khác đang giữ thiết bị nên app chưa thực hiện được yêu cầu này.";
        f.action="Chờ thao tác hiện tại xong hoặc bấm Dừng gán nút. Nếu dùng ứng dụng cấu hình chuột khác, dừng phiên ở đó rồi thử lại.";
    }else if(has("Dịch vụ phiên bản cũ")){
        f.stateUnknown=true;f.title="Dịch vụ nền đang dùng bản cũ";f.reason="Phiên gán nút hiện tại được mở bởi bản app trước và chưa hỗ trợ tính năng mới.";f.action="Bấm Dừng gán nút, đóng/mở lại giao diện bản mới rồi Lưu và áp dụng để cập nhật dịch vụ.";
    }else if(has("QLocalSocket") || has("Dịch vụ nền:") || has("khởi động được dịch vụ") || has("Dịch vụ nền chưa sẵn sàng") || has("Dịch vụ phiên bản cũ")){
        f.stateUnknown=true;f.title="Chưa liên lạc được với dịch vụ nền";
        f.reason="Giao diện chưa xác nhận được trạng thái dịch vụ. Phím tắt có thể vẫn đang chạy; không thể kết luận chỉ từ lỗi kết nối này.";
        f.action="Mở lại giao diện và kiểm tra trạng thái. Nếu báo dịch vụ phiên bản cũ, dừng phiên cũ trước rồi bật lại bằng bản app mới.";
    }else if(has("Tiện ích GNOME") || has("profile ứng dụng thuộc mẫu")){
        f.title="Chưa chuyển được cấu hình ứng dụng";f.reason="Tiện ích GNOME bị mất kết nối hoặc profile ứng dụng chưa khớp mẫu chuột.";f.action="Kiểm tra tiện ích GNOME trong Cài đặt, chọn đúng mẫu chuột và áp dụng lại.";
    }else if(has("identity") || has("different mouse model") || has("Invalid Lift") || has("định danh") || has("Thiết bị đã thay đổi")){
        f.title="Thiết bị hoặc cấu hình không khớp";
        f.reason="App chưa xác nhận được đúng chuột cần nhận cấu hình nên đã dừng thao tác.";
        f.action="Quét lại thiết bị, chọn đúng Lift hoặc MX Master 4 và kiểm tra cấu hình của mẫu đó trước khi áp dụng.";
    }else if(has("DPI is not supported") || has("DPI của phiên") || has("Button does not support") || has("Requested button") || has("Unsupported physical") || has("not reprogrammable")){
        f.title="Thiết lập chưa được chuột hỗ trợ";
        f.reason="Nút, gesture hoặc DPI đã chọn không khớp với khả năng thiết bị đang công bố.";
        f.action="Quét lại thiết bị rồi chọn mức DPI hoặc nút đang được bật trong giao diện.";
    }else if(has("Write virtual") || has("Synchronize virtual")){
        f.reason="App không gửi được sự kiện phím tới thiết bị nhập ảo của Ubuntu.";
        f.action="Dừng rồi bật lại gán nút; nếu còn lỗi, kiểm tra quyền uinput và xem Chi tiết kỹ thuật.";
    }else if(has("timeout") || has("disconnected") || has("offline") || has("No such device") || has("No such file") || has("hết 6 lần") || has("Chưa thấy chuột") || has("Mouse button configuration reset") || has("Mouse gesture configuration reset")){
        f.title="Chuột chưa phản hồi hoặc mất kết nối";
        f.reason="App không nhận được phản hồi cần thiết từ chuột. Có thể chuột đang ngủ, mất kết nối hoặc vừa đặt lại cấu hình.";
        f.action="Di chuyển chuột, kiểm tra đầu thu USB/Bluetooth rồi Quét lại thiết bị. Nếu vẫn lỗi, tắt/bật lại chuột và Lưu và áp dụng.";
    }else{
        f.reason="App nhận được lỗi chưa phân loại được nên chưa thể xác nhận thao tác thành công.";
        f.action="Mở Chi tiết kỹ thuật để xem nội dung lỗi và gửi lại khi cần kiểm tra. Cấu hình sẽ không tự được coi là đã áp dụng.";
    }
    return f;
}
}
