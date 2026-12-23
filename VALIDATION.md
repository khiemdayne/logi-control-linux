# Lift Control — trạng thái kiểm chứng 0.16

Bản 0.16 là bản phát triển, chưa phải bản ổn định tương đương Options+.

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

## 0.15 — MX Master 4

Đọc phần cứng thật qua đầu thu 046d:c548: tên MX Master 4, HID++ 4.5, slot 2, pin 45%, DPI 1000, capability 200–8000 bước 50. Feature controls index 13, các CID gán lại 0x52/0x53/0x56/0xc3/0xc4/0x1a0 đều có flags 0x531. Không sửa cấu hình Lift hiện có.

Kiểm thử mới: nhận diện giới hạn Lift/MX Master 4; từ chối model khác; JSON v5 và đọc Lift v4; tách file model/catalog; map nút bổ sung, nhấn/nhả Win, gesture/rawXY theo capability; khôi phục theo unit ID MX; UI chuyển mẫu, dải DPI 200–8000, lưu MX rồi tải lại Lift không mất shortcut. Dịch vụ kiểm tra model của profile trước khi chạy.

Đã xem ảnh giao diện MX offscreen. Phép thử --verify-device trên phần cứng sau đó không tìm thấy chuột phản hồi (timeout tại ping), nên chưa thực hiện ghi diversion trong phép thử đó. Chưa xác nhận phím tắt/gesture từ nút MX thật tới GNOME, khôi phục qua sleep hoặc Bluetooth MX. Không tuyên bố hỗ trợ chỉnh cuộn/rung/Actions Ring. Một phiên dịch vụ quản lý một chuột, chưa xử lý đồng thời hai mẫu.

Build Release 0.15 thành công, lượt CTest cuối đạt 15/15 (gồm tương thích dịch vụ cũ). Kiểm thử dịch vụ xác nhận GUI vẫn attach/detach và gửi Stop được với backend API cũ. Đã tạo gói LiftControl-0.15.0-Linux.deb.

## 0.16 — giao diện

Tách bốn trang với điều hướng, sơ đồ vector có nút bấm, bản dịch hành động chỉ ở lớp hiển thị và theme mới. Kiểm thử điều hướng DPI, bấm điểm trên hình mở đúng combo, lưu/tải cấu hình Lift/MX và toàn bộ kiểm thử nghiệp vụ. Xem ảnh offscreen của các trang MX sáng/tối; không coi đây là kiểm chứng nhấn chuột thật. Giữ backend phiên bản 0.15, không thêm giao tiếp phần cứng trong thay đổi giao diện.

Bản 0.16 cuối: build Release đạt, 15/15 CTest đạt; đã xem Lift sáng, MX sáng/tối và cả bốn trang MX; đã đóng gói LiftControl-0.16.0-Linux.deb.

## 0.16.1 — ảnh Lift

Ảnh cắt nền được nhúng qua RCC vào app và các test có Window. Kiểm thử xác nhận ảnh có sẵn khi chọn Lift, không hiện ảnh Lift khi chuyển MX và điểm bấm vẫn mở đúng hành động. Backend HID++ và dịch vụ không đổi.

0.16.1: build đạt, 15/15 CTest đạt; đã xem ảnh Lift sáng/tối với điểm bấm trên ảnh và tạo gói .deb.

## 0.17 — nhãn hành động

Nhãn theo hành động hiện tại, nối tới nút trên ảnh; trình chỉnh sửa riêng cho nút được chọn. Kiểm thử mở đúng nút bằng nhãn/điểm, chỉ hiện editor tương ứng, cập nhật nhãn shortcut, lưu và đóng editor; tiếp tục kiểm tra tách Lift/MX và cấu hình cũ. Không thay đổi HID++ hoặc hành động phát vào desktop.

0.17: lượt kiểm thử đầy đủ đạt 15/15; đã xem Lift sáng, MX tối và cửa sổ chỉnh phím tắt.

## 0.17.1 — lỗi có nguyên nhân và bước xử lý

Kiểm thử phân loại lỗi, ưu tiên lỗi khôi phục so với timeout, giữ nguyên lỗi gốc, không khẳng định bên quản lý khi chưa biết, tách quyền file/uinput/hidraw, không coi lỗi IPC là dịch vụ dừng, không khuyên ghi lại DPI chưa xác nhận. UI mô phỏng tín hiệu ended/result để xác nhận lỗi được dịch, hiện đúng trạng thái đã lưu/chưa lưu và giữ Chi tiết kỹ thuật. Không thực hiện reset hoặc ghi nút thật trong thay đổi này.

0.17.1 cuối: build Release đạt, 16/16 CTest đạt; kiểm thử UI xác nhận thông báo dừng của phiên cũ không ghi đè trạng thái đang áp dụng; đã xem ảnh thông báo ở chế độ tối và đóng gói .deb.

## 0.17.2 — ảnh MX

Nhúng ảnh MX Master 4 riêng qua RCC, đặt lại sáu anchor theo ảnh được cung cấp. Kiểm thử ảnh MX tồn tại, không dùng nhầm ảnh Lift, Back ở dưới Forward theo ảnh và các thao tác bấm nhãn/lưu cấu hình tiếp tục chạy. Không thay đổi giao tiếp phần cứng hoặc triển khai các tính năng cuộn/rung/Actions Ring từ screenshot.

0.17.2 cuối: build Release đạt, 16/16 CTest đạt; đã xem ảnh MX sáng/tối và ảnh Lift sau thay đổi; đã tạo gói LiftControl-0.17.2-Linux.deb.

## 0.18 — Actions Ring

Thêm nhấn/nhả Haptic CID 0x1a0, lựa chọn Actions Ring riêng trên nút đó, 8 ô cấu hình JSON v6, menu Qt riêng và vòng gửi lựa chọn về dịch vụ API 3. Phiên dịch vụ phát phím qua worker/uinput, dùng mã mở menu một lần để từ chối lựa chọn cũ. Không chạy lệnh shell tùy ý. Stop/chuyển profile vô hiệu hóa menu trước khi phát thao tác tiếp.

Kiểm thử riêng: trigger chỉ mở khi nhả, không mở lặp; profile v6 và đọc v5; từ chối hành động lạ và xung đột rawXY; phát/nhả Ctrl+C, Win, Print và media đúng mã; widget chọn/hủy/không replay; RPC không nhận token hết hiệu lực; UI lưu/tải 8 ô và Haptic mode.

Đã mở menu preview trên desktop thật và người dùng xác nhận menu hiện bình thường. Preview không phát phím; chưa coi đây là kiểm chứng Haptic thật → menu → tác dụng trong cửa sổ GNOME đích. Wayland có giới hạn vị trí/focus; chưa hỗ trợ hold-hover-release, menu con, macro hoặc phát rung phản hồi.

0.18 cuối: build Release đạt, 17/17 CTest đạt. Hàng đợi thao tác được kiểm thử không nhận trước ready, xóa khi Stop/reconnect, giới hạn 16 lệnh và không phát lại sau khi mở phiên mới. Đã xem ảnh menu/cấu hình, người dùng xác nhận preview thật hiện bình thường, đã đóng gói .deb. Chưa xác nhận chuỗi nút Haptic thật → menu → tác dụng tại ứng dụng đích.
