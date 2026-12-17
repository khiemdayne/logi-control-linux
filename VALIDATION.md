# Lift Control — trạng thái kiểm chứng 0.14

Bản 0.14 là bản phát triển, chưa phải bản ổn định tương đương Options+.

| Hạng mục | Kết quả có bằng chứng |
|---|---|
| Nhận diện Lift, pin, DPI, capability, unit ID | Đã đọc trên Lift thật qua đầu thu |
| Ghi DPI | Đã ghi lại 1000 DPI và đọc lại đúng trong giai đoạn 0.3 |
| Tạo bàn phím/chuột uinput | Đã tạo/hủy thành công ở các giai đoạn trước |
| Gán nút và raw XY: ghi/read-back/restore | Có kiểm thử giả lập, phép thử thật 0.9 timeout trước khi ghi |
| Router và nhả phím, shortcut, gesture | Kiểm thử giả lập đạt |
| Phát/thu sự kiện ở kernel | Chưa xác minh: thiếu quyền đọc node thử; không có phím thử nào được phát |
| Nút Lift thật → hành động GNOME | Chờ thao tác kiểm chứng của người dùng |
| Gesture thật | Chờ thao tác kiểm chứng của người dùng |
| Rút/cắm đầu thu, sleep/wake | Chỉ có kiểm thử phục hồi giả lập |
| Khay và đăng nhập lại GNOME | Chưa kiểm chứng trực tiếp |
| Socket mở lại GUI, SIGTERM, autostart file, lưu UI | Kiểm thử tiến trình/UI offscreen đạt |
| Bluetooth | Chưa kiểm chứng |
| Profile theo ứng dụng | Đã triển khai catalog, UI, bridge GNOME 46; kiểm thử mock/private D-Bus đạt, chưa kiểm chứng đầu cuối trên GNOME |

Các kiểm thử trong CTest không tự thực hiện các thao tác vật lý hoặc chứng minh tương thích desktop. Chế độ Kiểm tra chuột và hộp thoại Thử phím tắt hỗ trợ thu thập kết quả thực tế, không tự đánh dấu các mục thủ công là đạt.

Người dùng đã báo đã thực hiện được bước kiểm tra ở bản 0.9; chưa có nhật ký chi tiết để suy rộng thành xác nhận tất cả gesture/phím tắt/sleep-wake.

0.10.1: 13 bộ kiểm tra đạt sau khi bổ sung hồi quy cho hủy chuyển profile, mất service GNOME và giữ lỗi khôi phục chưa xác nhận. Chưa có kiểm chứng mới về Bluetooth hoặc suspend/resume thật trong lượt sửa này.

0.12: thêm chỉnh biểu mẫu khi phiên đang chạy và giao dịch Áp dụng thay đổi; mặc định giao diện sáng, tùy chọn tối có lưu. Kiểm thử UI hồi quy và render sáng/tối đạt. Chưa có kiểm chứng mới cho chuyển cấu hình khi bấm Lift thật trong lượt này.

## Kiểm tra 0.13

Build Release thành công; toàn bộ 13 CTest đạt. Kiểm tra bổ sung: retry discovery hữu hạn và dừng khi đã kết nối, dò âm thầm không khóa biểu mẫu, nút theme nhớ lựa chọn. Đã xem ảnh giao diện sáng/tối offscreen. Theo dõi udev và wake chưa kiểm chứng bằng rút/cắm hoặc sleep trên phần cứng thật.

## Sửa phục hồi 0.13.1

Phát hiện ngân sách 6 lần phục hồi bị dùng chung suốt phiên, kể cả sau khi đã chạy ổn định trở lại. Giờ reset ngân sách sau một phiên hoạt động ít nhất 60 giây; vòng lỗi liên tục vẫn giới hạn 6 lần. Bổ sung nhật ký session.log trong AppLocalDataLocation (không ghi nội dung phím bấm), xoay file ở 256 KiB. Chưa xác nhận đây là nguyên nhân duy nhất của báo cáo nút Meta+D ngừng hoạt động; cần tái hiện trên phần cứng để kết luận.

## 0.13.2 — heartbeat timeout

Nhật ký máy người dùng xác nhận phiên ngắt sau 36 giây và 2,5 giây vì HID++ timeout. Heartbeat giờ thử lại tối đa 3 lần cho từng truy vấn đọc bị timeout; không thử lại ghi hoặc lỗi quyền/protocol. Kiểm thử giả lập bao gồm timeout rồi thành công, hết ngân sách, lỗi vĩnh viễn và hủy. Bổ sung feature/function vào lỗi timeout và kết quả probe phục hồi vào session.log. Chưa khẳng định hết lỗi trên Lift thật.

## 0.13.3 — phím Windows riêng

Parser hỗ trợ Meta/Win/Super/Windows riêng và alias trong tổ hợp. Kiểm thử nhấn/nhả KEY_LEFTMETA qua router, alias và từ chối tổ hợp chưa hoàn chỉnh. Hành động GNOME thực tế cần kiểm chứng trên desktop.

## 0.13.4

Gộp nút lưu và áp dụng; kiểm thử UI kiểm tra chỉ còn một nút, lưu khi không có thiết bị, cập nhật phiên, hủy và từ chối thiết bị khác.

## 0.14 — dịch vụ nền

Tách tiến trình QCoreApplication `--daemon` sở hữu ButtonSession/HID++/uinput. GUI dùng IPC user-only, attach khi mở lại, detach khi đóng; Stop vẫn chờ khôi phục. Dịch vụ theo dõi profile GNOME và tùy chọn khôi phục cấu hình lúc đăng nhập; không tự chạy bằng root.

Kiểm thử tích hợp: khởi động dịch vụ thật không phần cứng, singleton, quyền socket, lệnh sai bị từ chối, GUI thoát không tắt dịch vụ, shutdown sạch. Backend giả lập phiên đang chạy để kiểm tra GUI mở/đóng hai lần không gửi Stop/Start và CLI Stop gửi đúng lệnh. Các kiểm thử này không xác nhận nhấn nút thật sau khi đóng GUI; cần thử trên desktop người dùng. Các kiểm thử HID++/khôi phục trước đó tiếp tục áp dụng cho worker chạy trong dịch vụ.
