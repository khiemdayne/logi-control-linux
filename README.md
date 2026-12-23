# Logi Control Linux

Ứng dụng desktop C++/Qt cho Logitech Lift và MX Master 4 trên Ubuntu 24.04. Dự án độc lập, không thuộc Logitech.

## Bản 0.18 — Actions Ring trên Ubuntu

Đây là menu tròn thao tác nhanh gợi theo [Actions Ring của Logitech](https://support.logi.com/hc/en-ca/articles/28321445268247-Getting-Started-MX-Master-4).

1. Nếu đang chạy bản cũ, **Dừng gán nút**, đóng rồi mở giao diện bản 0.18.
2. Chọn MX Master 4, bấm nhãn Haptic trên ảnh, chọn **Actions Ring**.
3. Đặt hành động cho 8 ô, rồi **Lưu và áp dụng**.
4. Nhấn rồi nhả Haptic để mở menu; bấm biểu tượng để chạy. Bấm ×, Esc hoặc nhấn Haptic lần nữa để hủy. Menu tự đóng sau 20 giây nếu không chọn. Bàn phím 1–8 cũng chọn được ô khi menu có focus.

Mặc định: Tệp tin, Tổng quan, Hiện màn hình nền, Sao chép, Dán, Chụp màn hình, Phát/tạm dừng và Hoàn tác. Có thể chọn Làm lại, Không làm gì hoặc phím tắt riêng. Tệp tin mở thư mục người dùng qua `xdg-open`; các thao tác khác phát phím qua uinput của phiên gán nút. Phím tắt GNOME tùy chỉnh trên máy có thể thay đổi hiệu lực các hành động mặc định.

**Xem thử Actions Ring** trong trình chỉnh Haptic chỉ hiện menu, không phát hành động. Chế độ thực chạy trong tiến trình riêng do dịch vụ mở, nên vẫn dùng được khi đóng giao diện chính. Dừng/đổi profile sẽ hủy menu đang mở và các lựa chọn cũ không được phép phát hành động. Haptic không thể đồng thời làm nút giữ gesture và mở Ring.

Giới hạn bản đầu: nhấn/nhả rồi bấm biểu tượng, chưa có giữ/di chuyển/nhả để chọn, vòng menu lồng nhau, macro hay rung phản hồi khi rê ô. X11 đặt menu gần con trỏ nếu màn hình đủ chỗ. Wayland do compositor quyết định vị trí cửa sổ, nên không bảo đảm ngay dưới con trỏ; xem [giới hạn cửa sổ Qt/Wayland](https://doc.qt.io/qt-6/application-windows.html). Lỗi mở menu được báo riêng, không giả định các phím tắt khác đã dừng.

Cấu hình mới JSON version 6, vẫn đọc Lift/MX version 1–5. Khi tính năng mới cần dịch vụ API 3, app tự cập nhật dịch vụ cũ đang rảnh; nếu phiên cũ còn chạy thì yêu cầu Dừng trước. Không tự bật Ring lên cấu hình Haptic đang dùng.

Có thể xem menu không phát phím bằng:

```bash
./build/lift-control --actions-ring --preview
```

## Bản 0.17.2 — ảnh MX Master 4

MX Master 4 dùng ảnh sản phẩm tách nền từ ảnh Options+ do người dùng cung cấp, với nhãn bấm theo vị trí thực tế. Ảnh Lift và MX được nhúng riêng trong app; đổi mẫu sẽ đổi đúng ảnh và nhóm nút. Hình có con lăn ngang nhưng chưa có cấu hình cuộn ngang, chỉnh rung hoặc Actions Ring trong bản này. Chi tiết nguồn ảnh và xử lý nằm trong `assets/README.md`.

## Bản 0.17.1 — thông báo lỗi

Thông báo gán nút, DPI và lưu file trình bày bằng tiếng Việt: chuyện gì xảy ra, trạng thái cấu hình đã lưu hay chưa xác nhận và bước xử lý tiếp theo. **Chi tiết kỹ thuật** giữ nguyên lỗi gốc để chẩn đoán. Thông báo dừng thành công của phiên cũ không ghi đè trạng thái đang áp dụng hoặc chuyển profile.

- Nút còn trạng thái gán khác: có thể từ phiên cũ chưa khôi phục hoặc ứng dụng khác; không khẳng định bên nào nếu chưa có bằng chứng. Dừng ứng dụng quản lý khác nếu có, tắt/bật chuột rồi quét và áp dụng lại.
- Khôi phục nút thất bại: báo rõ có thể còn nút bị chuyển sang phần mềm, hướng dẫn tắt/bật chuột.
- Lỗi đọc lại DPI: không báo đã áp dụng thành công; yêu cầu quét đọc DPI thực tế.
- Thiếu quyền thiết bị và thiếu quyền uinput có hướng dẫn riêng. Lỗi ghi file không bị nhầm thành quyền chuột.
- Lỗi liên lạc dịch vụ không khẳng định phím tắt đã dừng, vì dịch vụ có thể còn chạy độc lập.

Đây là thay đổi thông báo và trạng thái giao diện, không tự xóa trạng thái gán trên phần cứng hay tự cấp quyền hệ thống.

## Bản 0.17 — cấu hình trực tiếp trên chuột

Trang Gán nút hiển thị nhãn hành động quanh ảnh/sơ đồ, có đường nối đến vị trí nút. Bỏ bảng tên vị trí và số thứ tự trên trang chính. Nhãn phản ánh cấu hình đang chỉnh: Quay lại, Tiến tới, Nhấn con lăn hoặc chính phím tắt đã gán.

Bấm nhãn hoặc điểm trên chuột để mở cửa sổ chọn hành động của duy nhất nút đó, nhập phím tắt nếu cần rồi **Lưu và áp dụng**. Các trang DPI, Cử chỉ và Cài đặt vẫn riêng biệt. Đóng cửa sổ chỉnh nút chưa lưu vẫn giữ thay đổi trong biểu mẫu; nút Lưu và áp dụng ở màn hình chính dùng được như trước. Đổi mẫu chuột sẽ đóng trình chỉnh sửa.

## Bản 0.16.1 — ảnh Lift

Thay sơ đồ Lift bằng ảnh sản phẩm tách nền, nâng độ phân giải từ ảnh Options+ do người dùng cung cấp. Ảnh được nhúng trong binary qua Qt Resources; không cần giữ thư mục Downloads. Bốn điểm bấm được căn theo ảnh để mở đúng nút. Nguồn và cách xử lý ảnh ghi trong `assets/README.md`.

MX Master 4 vẫn dùng sơ đồ riêng; chưa có ảnh MX từ người dùng. Khi chia sẻ mã nguồn cần giữ cả thư mục `assets/` để build được.

## Bản 0.16 — giao diện mới

- Thanh điều hướng riêng: **Gán nút**, **Con trỏ & DPI**, **Cử chỉ**, **Cài đặt**. Màn hình chính không còn danh sách tùy chọn nâng cao kéo dài.
- Sơ đồ Lift/MX có các điểm đánh số. Bấm số để mở lựa chọn hành động của nút tương ứng; cũng dùng được bàn phím. Sơ đồ minh họa, không phải ảnh sản phẩm hoặc cảm biến nút được nhấn.
- Hành động hiển thị tiếng Việt (Quay lại, Tiến tới, Phím tắt bàn phím, Giữ chức năng gốc…). Mã cấu hình cũ được giữ tương thích.
- Trang DPI có giá trị lớn và thanh độ nhạy; trang Cài đặt chứa GNOME, khởi động, khay và kiểm tra nút. Nút Dừng xuất hiện khi đang xử lý hoặc đang ở chế độ kiểm tra.
- Màu sáng/tối được làm lại với nền dịu, khung nội dung riêng và điểm nhấn tím. Sáng vẫn là mặc định.

Đóng giao diện cũ rồi mở lại binary `build/lift-control` để dùng bản mới. Giao tiếp chuột và dịch vụ nền giữ nguyên so với 0.15.

## Bản 0.15 — Lift và MX Master 4

Chọn **Logitech Lift** hoặc **MX Master 4** ở cột thiết bị. Dừng gán nút trước khi chuyển mẫu; mỗi lần dịch vụ quản lý một chuột. Nếu có nhiều chuột cùng mẫu phản hồi, app yêu cầu chỉ kết nối một chuột mẫu đó để tránh chọn nhầm.

MX Master 4 hỗ trợ trong bản này:

- Nhận diện qua HID++, đọc pin, DPI và các nút được thiết bị công bố.
- Thanh DPI bám capability thực tế: chiếc MX đã đọc được 200–8000, bước 50. Lift vẫn dùng dải thiết bị công bố (chiếc Lift trước đó 400–4000, bước 100).
- Gán nút giữa, hai nút hông, nút gesture ngón cái, SmartShift và Haptic: phím tắt (gồm Win riêng), media hoặc Disabled. Native giữ chức năng gốc. Nút không công bố khả năng gán sẽ bị vô hiệu hóa.
- Gesture 4 hướng với nút có rawXY, dịch vụ nền và profile ứng dụng GNOME.
- Các nút SmartShift/Haptic ở đây chỉ được gán lại như nút nhấn; chưa có chỉnh lực rung, ngưỡng SmartShift, cuộn ngang hoặc Actions Ring.

Tên CID 0xc3 (gesture), 0xc4 (SmartShift), 0x1a0 (Haptic) được đối chiếu bảng CONTROL của [Solaar](https://github.com/pwr-Solaar/Solaar/blob/master/lib/logitech_receiver/special_keys.py). Dùng **Kiểm tra chuột** để xác nhận vị trí nút trên chuột thật: bật kiểm tra, nhấn từng nút và xem dòng BUTTONS; dừng kiểm tra trước khi gán.

Cấu hình riêng trong thư mục XDG `LiftControl/LiftControl/`:

| Mẫu | Cấu hình | Profile ứng dụng |
|---|---|---|
| Lift | `lift.json` | `app-profiles.json` |
| MX Master 4 | `mx-master-4.json` | `mx-master-4-app-profiles.json` |

JSON mới là version 5; vẫn đọc cấu hình Lift version 1–4. Không chép cấu hình Lift sang MX. Nếu nâng cấp khi dịch vụ 0.14 còn chạy, hãy Dừng gán nút trước; lần bật tiếp theo cập nhật dịch vụ cũ đang rảnh. Đóng rồi mở lại GUI mới để thấy bản 0.15. Quyền đầu thu 046d:c548 hiện có dùng được trên chiếc MX đã kiểm tra; Bluetooth MX chưa kiểm chứng.

## Bản 0.14 — dịch vụ nền độc lập

- **Lưu và áp dụng / Bật gán nút** tự khởi động tiến trình `lift-control --daemon` không có giao diện. Dịch vụ giữ HID++/uinput; cửa sổ chỉ gửi lệnh qua socket riêng của người dùng.
- **Đóng giao diện**, bấm X hoặc thoát tiến trình GUI vẫn giữ phím tắt/gesture. Mở app lại sẽ kết nối vào phiên nền hiện có.
- **Dừng gán nút** mới dừng xử lý và khôi phục nút chuột. Chế độ kiểm tra nút vẫn chạy tạm trong giao diện và dừng khi đóng.
- Khi bật **Chạy khi đăng nhập Ubuntu**, XDG autostart chạy dịch vụ thay vì cửa sổ. Bật thêm **Tự áp dụng cấu hình đã lưu khi mở ứng dụng** để tự khôi phục cấu hình lúc đăng nhập. Thiết lập autostart đã bật từ bản cũ được cập nhật khi mở GUI mới.
- Tự chuyển profile GNOME do dịch vụ theo dõi, tiếp tục khi đóng cửa sổ. Dịch vụ đọc lại danh mục đã lưu khi đổi ứng dụng.
- Không cần cấp quyền mới so với hidraw/uinput hiện có. Không chạy daemon bằng sudo.

```bash
./build/lift-control --service-status    # trạng thái phiên nền
./build/lift-control --service-stop      # dừng gán nút, giữ dịch vụ chờ
./build/lift-control --service-shutdown  # khôi phục nút và thoát dịch vụ
```

Dịch vụ tự khởi động khi áp dụng cấu hình, không cần chạy lệnh daemon thủ công. Nếu chạy thủ công bằng `--daemon --restore`, việc khôi phục lúc khởi động vẫn tuân theo tùy chọn tự áp dụng. Dịch vụ có cùng vòng đời phiên người dùng; chưa hỗ trợ giữ phím tắt sau khi đăng xuất. Các kiểm thử dịch vụ không phát sự kiện trên chuột thật.

## Các tính năng khác

- Giao diện Qt Widgets viết bằng C++, không dùng Python/QML.
- Lớp giao tiếp HID++ 2 bằng C++ trực tiếp qua Linux hidraw, không phụ thuộc Solaar.
- Kiểm tra report descriptor trước khi gửi truy vấn; dò slot 1–6 của đầu thu và địa chỉ trực tiếp Bluetooth.
- Đọc tên, phiên bản giao thức, phần trăm pin (khi thiết bị hỗ trợ) và DPI qua feature discovery.
- Đọc thiết bị trong luồng nền, có timeout; không quét lặp khi đã kết nối. Theo dõi hidraw qua udev và dò lại âm thầm khi cắm thiết bị hoặc máy thức dậy; nút Quét lại vẫn dùng được.
- Lệnh `--probe` xuất JSON chẩn đoán, không cần mở giao diện.
- Chỉnh biểu mẫu DPI và hành động của ba nút; lưu/đọc JSON bằng atomic write.
- Cấu hình nằm trong đường dẫn ứng dụng theo XDG (`LiftControl/LiftControl/lift.json`).
- Nút **Áp dụng DPI** ghi độ nhạy lên Lift, xác minh lại tên/feature/capability trước khi ghi và đọc lại để xác nhận kết quả.
- Thanh trượt bám các mức DPI thiết bị công bố; chỉ bật áp dụng khi tìm thấy đúng một Lift và đọc được capability.
- Gán nút giữa/hai nút hông: Back, Forward, Middle click, Play/Pause, Volume up/down, Disabled hoặc Keyboard shortcut. Nút có chức năng mặc định vẫn dùng đường nhập native.
- Chuyển các nút đã thay đổi sang sự kiện HID++, phát hành động qua hai thiết bị uinput (mouse/media) để dùng với Wayland/X11.
- Nút **Bật gán nút / Dừng gán nút**; đọc lại cờ diversion, khôi phục khi dừng/đóng cửa sổ/SIGINT/SIGTERM. Chỉ thay đổi diversion tạm thời; không ghi cờ persist hoặc remap native.
- Heartbeat khoảng 2 giây kiểm tra kết nối và cờ diversion. Khi mất kết nối/reset cấu hình, giải phóng nút ảo, thử khôi phục nút vật lý rồi chờ đúng chiếc Lift quay lại bằng unit ID.
- Tối đa 6 lần chờ trong mỗi phiên (1, 2, 4, 8, 16, 30 giây), ngân sách reset sau khi phiên nối lại đã hoạt động ổn định ít nhất 60 giây. Khôi phục DPI thực tế ở lúc bắt đầu phiên và gán nút; Dừng/Thoát hủy chờ.
- Không tự thử lại lỗi quyền, cấu hình không hợp lệ, xung đột hoặc ghi DPI chưa xác nhận. Không phục hồi bằng tên/đường dẫn nếu thiếu unit ID.
- Khay hệ thống với Mở / Dừng gán nút / Thoát. Có tùy chọn đóng cửa sổ để thu xuống khay, mặc định tắt. Nếu không có khay hệ thống, đóng cửa sổ sẽ thoát giao diện; dịch vụ nền tiếp tục gán nút.
- Tự áp dụng cấu hình đã lưu khi mở và chạy khi đăng nhập qua XDG autostart, đều mặc định tắt. Autostart trỏ tới đường dẫn tuyệt đối của binary đang chạy, có xử lý khoảng trắng và ký tự đặc biệt.
- Chỉ một GUI cho mỗi người dùng; mở lần hai sẽ hiện lại cửa sổ của tiến trình đang chạy. CLI và GUI vẫn khóa truy cập phần cứng riêng để tránh thao tác đồng thời.
- Phím tắt tùy chỉnh cho ba nút, một tổ hợp phím mỗi nút. **Chưa có macro nhiều bước.** Từ 0.14, xử lý nút chạy trong daemon riêng.
- Phần mềm từ chối sửa nút có diversion/remap của cấu hình khác. Có khóa để tránh các tiến trình Lift Control thao tác cùng lúc.
- Áp dụng DPI và lưu JSON là hai thao tác riêng; chưa tự áp dụng lại sau đăng nhập/kết nối lại.
- Đã kiểm chứng trên Lift thật qua đầu thu: HID++ 4.5, slot 2, pin 95%, DPI 1000; capability 400–4000 bước 100. Đã ghi lại 1000 DPI và đọc lại thành công. Chưa thử đổi sang mức khác hoặc kiểm chứng Bluetooth.
- Không hiển thị dữ liệu giả khi không đọc được thiết bị.
- Không cần root khi chạy sau khi cấp ACL hidraw/uinput. Không tự cài udev rule; không dùng EVIOCGRAB.

## Build

Ưu tiên Qt 6; tự dùng Qt 5.15 nếu máy chỉ có Qt 5.

```bash
sudo apt install build-essential cmake qt6-base-dev pkg-config libudev-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
./build/lift-control
```

Đóng gói: `cd build` rồi `cpack -G DEB`. Chỉ cài gói sau khi kiểm tra trên máy mục tiêu.

## Các bước tiếp theo

1. Mở rộng kiểm chứng DPI/gán nút đầu cuối và qua Bluetooth; lưu định danh thiết bị ổn định.
2. Tách dịch vụ C++ và D-Bus; timeout, reconnect, xác nhận read-back trước khi báo áp dụng thành công.
3. Kiểm chứng đầu cuối gán nút trên Wayland và bổ sung gesture; hỗ trợ kết nối lại.
4. Kiểm chứng vật lý tự kết nối lại/sleep-wake và xử lý thiết bị vẫn giữ diversion sau lỗi khôi phục.
5. Kiểm thử phần cứng, sleep/wake, cài/gỡ `.deb`; profile theo ứng dụng làm sau.

## Tài liệu kỹ thuật

- https://github.com/pwr-Solaar/Solaar
- https://github.com/PixlOne/logiops
- https://docs.kernel.org/hid/hidraw.html
- https://doc.qt.io/qt-6/qsavefile.html

## Chẩn đoán và cấp quyền đầu thu

```bash
./build/lift-control --probe
```

Mã thoát 0: ít nhất một thiết bị phản hồi. Mã thoát 2: không có thiết bị phản hồi; xem `diagnostics`. Giá trị `-1` cho pin/DPI nghĩa là chưa đọc được. Kết quả chỉ phản ánh thời điểm truy vấn; chuột ngủ có thể timeout.

Trên máy phát triển, đầu thu có VID:PID `046d:c548`, các node `/dev/hidraw*` thuộc root và quyền `0600`. Quy tắc sau cấp ACL cho phiên đăng nhập cục bộ đang hoạt động, không mở quyền cho mọi tài khoản. Chưa tự cài hoặc thay đổi quyền hệ thống.

Chạy trong thư mục dự án để cài quy tắc đã chuẩn bị:

```bash
sudo install -m 0644 packaging/70-lift-control-bolt.rules /etc/udev/rules.d/70-lift-control-bolt.rules
sudo udevadm control --reload-rules
```

Rút/cắm lại đầu thu, di chuyển chuột rồi chạy lại `--probe`. Quy tắc này dành cho đầu thu `c548`; Bluetooth cần kiểm chứng riêng. Không chạy toàn bộ GUI bằng root.

Gỡ quy tắc nếu cần:

```bash
sudo rm /etc/udev/rules.d/70-lift-control-bolt.rules
sudo udevadm control --reload-rules
```

Rút/cắm lại đầu thu để cập nhật ACL. Gói `.deb` hiện không tự cài quy tắc udev.

## Kiểm thử

`core-tests`: lưu/đọc atomic, dữ liệu lỗi, deduplicate interface.

`hidpp-tests`: framing, report descriptor, khớp slot/function/software ID, bỏ notification và lỗi không liên quan, phản hồi ngắn/truncated, ping challenge, chia đoạn tên, feature discovery, battery capability, phân tích dải/danh sách DPI, từ chối DPI không hỗ trợ, từ chối thiết bị khác Lift và phát hiện sai lệch read-back.

`ui-smoke`: mở/đóng UI offscreen, không truy cập phần cứng.

## Áp dụng DPI

Trong giao diện, chọn mức DPI rồi bấm **Áp dụng DPI**. Đóng ứng dụng đang chạy trước khi thay binary bằng bản build mới. Gán nút được bật riêng bằng nút **Bật gán nút**.

Hoặc dùng CLI (lệnh này thay đổi DPI trên chuột):

```bash
./build/lift-control --set-dpi 1200
```

Chỉ báo `success: true` sau khi đọc lại đúng DPI. Nếu lệnh ghi timeout hoặc đọc lại lỗi, trạng thái thiết bị có thể đã thay đổi; chạy `--probe` để kiểm tra. Không tự retry lệnh ghi.

## Gán nút (0.4)

Đã xác nhận capability thực tế của Lift: CID 0x52 (nhấn giữa), 0x53 (hông sau), 0x56 (hông trước) cho phép reprogram/divert. Các kiểm thử giả lập về nhấn/nhả, nhiều nút chung một hành động, lọc sự kiện và đọc lại diversion đã đạt. **Chưa kiểm chứng sự kiện nút vật lý → hành động trên desktop** vì tài khoản chưa được truy cập `/dev/uinput`.

Cấp quyền uinput cho phiên người dùng cục bộ (thiết bị này cho phép ứng dụng phát sự kiện nhập ảo):

```bash
sudo install -m 0644 packaging/70-lift-control-uinput.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger --action=add --subsystem-match=misc --sysname-match=uinput
sudo udevadm settle
./build/lift-control --check-input
```

Nếu `/dev/uinput` không tồn tại, chạy `sudo modprobe uinput` trước khi trigger. `--check-input` tạo/hủy thiết bị ảo để kiểm tra, không phát phím hoặc thay đổi thiết lập chuột. Nếu thành công, chạy ứng dụng, đổi chức năng một nút và bấm **Bật gán nút**. Có thể sửa hành động ngay khi đang gán và bấm **Áp dụng thay đổi**. Để đổi DPI, dừng gán nút rồi dùng **Áp dụng DPI**. Bật gán nút không tự lưu JSON; nút Lưu ghi biểu mẫu riêng.

Từ 0.14, Đóng giao diện giữ nguyên phiên nền; Dừng gán nút hoặc --service-shutdown mới khôi phục các nút đã xử lý. Nếu tiến trình bị SIGKILL hoặc chuột mất kết nối đúng lúc khôi phục, tắt/bật lại chuột để xóa diversion tạm thời. Ứng dụng không tự giành quyền từ Solaar/logiops; tắt các công cụ cấu hình khác trước khi dùng.

Gỡ quyền uinput: xóa `/etc/udev/rules.d/70-lift-control-uinput.rules`, reload và trigger như trên. Gói `.deb` không tự cài các quy tắc quyền hệ thống.

## Chạy nền và tự khởi động (0.5)

1. Chọn DPI/hành động nút, bấm **Lưu cấu hình**.
2. Bật **Tự áp dụng cấu hình đã lưu khi mở ứng dụng** (có hiệu lực từ lần mở tiếp theo).
3. Bật **Đóng cửa sổ để thu xuống khay hệ thống** nếu muốn tiếp tục gán nút khi đóng cửa sổ.
4. Bật **Chạy khi đăng nhập Ubuntu** nếu muốn mở tự động. Nên cài `.deb` rồi bật tùy chọn này để đường dẫn binary ổn định.
5. Chọn **Thoát ứng dụng** hoặc Thoát từ khay để dừng và khôi phục nút hoàn toàn.

Tự áp dụng chờ đúng một Lift phản hồi, kiểm tra DPI hỗ trợ, chỉ ghi khi DPI khác cấu hình đã lưu, sau đó bật gán nút nếu có hành động tùy chỉnh. Tự áp dụng ban đầu chỉ thử một lần trong mỗi lần mở ứng dụng; khi một phiên gán nút đã hoạt động bị mất kết nối, cơ chế phục hồi 0.6 có thể nối lại có giới hạn. Nếu lúc mở chưa có Lift, ứng dụng quét mỗi 10 giây để chờ thiết bị. Thiết lập chưa lưu trên biểu mẫu không được dùng cho tự áp dụng.

`--background` thu xuống khay khi khay sẵn sàng. Nếu không có khay, cửa sổ vẫn hiện. `--no-hardware` mở giao diện không truy cập thiết bị, dùng cho kiểm thử desktop. Không có quyền hệ thống mới cần cài cho phần chạy nền.

Tùy chọn UI nằm trong QSettings cùng thư mục cấu hình ứng dụng. Autostart tạo `~/.config/autostart/lift-control.desktop` (hoặc theo XDG_CONFIG_HOME); bỏ chọn sẽ ghi `Hidden=true`. Việc tạo file này chỉ xảy ra khi người dùng đổi tùy chọn trong UI.

`desktop-tests` kiểm tra bật/tắt autostart, trích dẫn đường dẫn có khoảng trắng, chặn ký tự xuống dòng, mở lại tiến trình đang chạy qua socket và dọn khóa khi nhận SIGTERM. Chạy offscreen; chưa kiểm chứng khay hệ thống và đăng nhập lại trên GNOME thực tế.

## Phục hồi kết nối (0.6)

Chỉ tự phục hồi một phiên gán nút đã từng hoạt động, không tự retry vô hạn lỗi khởi động. Hồ sơ hành động của phiên được giữ nguyên trong bộ nhớ, kể cả chưa bấm Lưu. DPI phục hồi là DPI đang có hiệu lực khi bắt đầu phiên, không lấy từ thanh trượt chưa áp dụng. Sau khi tìm lại unit ID, phần mềm xác minh lại ID ngay trước thao tác ghi và đọc lại DPI trước khi bật diversion.

Đã đọc được unit ID trên Lift thật; các tình huống phục hồi mới được kiểm thử bằng backend giả lập. Chưa thực hiện tắt/bật chuột, rút đầu thu hoặc suspend/resume thực tế. Lỗi khôi phục khi mất kết nối có thể để lại diversion tạm thời; nếu thiết bị quay lại vẫn báo nút do cấu hình khác quản lý, ứng dụng dừng và yêu cầu tắt/bật lại chuột, không tự xóa cấu hình đó.

Thử trên máy Ubuntu:

1. Bật gán nút và kiểm tra hành động đang hoạt động.
2. Tắt/bật Lift hoặc rút/cắm lại đầu thu trong thời gian chờ.
3. Kiểm tra trạng thái Chờ phục hồi chuyển về Đang hoạt động và hành động nút trở lại.
4. Thử Dừng khi đang chờ: không được tự bật phiên trở lại.
5. Thử sleep/wake và kiểm tra lại chức năng nút.

`recovery-tests` kiểm tra nhận diện đúng thiết bị khi đường dẫn/slot thay đổi, từ chối ID thiếu/trùng, không ghi DPI lên Lift khác, xác nhận DPI, giới hạn retry, hủy và lỗi vĩnh viễn. Phục hồi này nằm trong tiến trình Qt đang chạy, không phải dịch vụ hệ thống.

## Phím tắt tùy chỉnh (0.7)

Chọn **Keyboard shortcut** ở nút cần sửa, nhập một tổ hợp, ví dụ `Ctrl+C`, `Ctrl+V`, `Ctrl+Shift+V`, `Alt+Tab`, `Meta+Left`, rồi **Lưu cấu hình** và **Bật gán nút**. `Meta` là Super/Windows. Nếu đang chạy gán nút, sửa xong bấm **Áp dụng thay đổi**.

Hỗ trợ Ctrl/Alt/Shift/Meta kết hợp A–Z, 0–9, F1–F12, mũi tên, Home/End, PgUp/PgDown, Insert/Delete, Backspace, Tab, Space, Return/Enter và Esc. Bản này dùng vị trí phím theo bàn phím US để ánh xạ sang Linux evdev; bố cục khác có thể tạo ký tự/hành động khác. Chưa hỗ trợ dấu câu, NumPad, phím bổ trợ đứng một mình hoặc chuỗi nhiều tổ hợp liên tiếp. Ô nhập là văn bản, không ghi phím trực tiếp nên có thể nhập các phím tắt desktop như Alt+Tab.

Nhấn giữ nút chuột sẽ giữ cả tổ hợp; nhả nút chuột sẽ nhả tổ hợp. Phím bổ trợ được nhấn trước phím chính và nhả sau phím chính. Hai nút dùng chung Ctrl sẽ không nhả Ctrl khi một nút vẫn giữ. Các tổ hợp đang giữ đồng thời có chung trạng thái bàn phím ảo, giống việc giữ nhiều phím trên một bàn phím.

Từ bản 0.8, cấu hình ghi mới dùng JSON version 3, vẫn đọc version 1/2. Cấu hình phím tắt không hợp lệ bị từ chối trước khi lưu hoặc bật gán nút. Không cần thêm quyền hệ thống so với bản 0.4 nếu uinput đã hoạt động.

`shortcut-tests` kiểm tra mã phím, thứ tự modifier, chuyển tổ hợp, giữ/nhả chung Ctrl, nhả toàn bộ khi dừng, từ chối chuỗi không hỗ trợ, lưu/đọc version 2 và tương thích version 1. Chưa thử sự kiện nút vật lý → phím tắt trên ứng dụng GNOME; cần thử bằng thao tác trên Lift thật.

## Gesture bốn hướng (0.8)

Gesture mặc định tắt. Bật **Gesture khi giữ nút**, chọn một trong hai nút hông hoặc nút giữa, đặt ngưỡng di chuyển và phím tắt cho Lên/Xuống/Trái/Phải. **Lưu cấu hình → Bật gán nút** để sử dụng. Nếu phiên đang chạy, sửa xong bấm **Áp dụng thay đổi**.

Giữ nút đã chọn, di chuyển rồi nhả: mỗi lần giữ chỉ chạy một hành động. Con trỏ tạm dừng khi giữ nút gesture. Nhấn thả mà chưa vượt ngưỡng sẽ thực hiện hành động thường của nút đó (ví dụ Back). Nếu di chuyển lớn theo đường chéo mà chưa rõ hướng, không chạy hành động. Hướng đã nhận diện đầu tiên được giữ đến lúc nhả nút. Ngưỡng tính theo số đếm cảm biến, phụ thuộc DPI; tăng ngưỡng nếu dễ kích hoạt nhầm.

Trước khi bật, ứng dụng kiểm tra capability raw XY của nút. Chỉ đặt cờ diversion/raw XY tạm thời, xác nhận bằng đọc lại; khi dừng, hủy gesture đang giữ và thử xóa cả hai cờ đã đặt. Không chạy hành động gesture đang dang dở khi Dừng hoặc mất kết nối. Nếu mất kết nối khiến không khôi phục được cờ, tắt/bật lại chuột.

Cấu hình version 3 lưu một bộ gesture cho một nút. Cấu hình version 1/2 được đọc với gesture tắt. Các phím tắt hướng dùng cùng tập phím hỗ trợ ở phần 0.7.

`gesture-tests` kiểm tra chuyển động signed 16-bit, bốn hướng, ngưỡng rung, chuyển động chéo, khóa hướng đầu tiên, nhấn thả tại chỗ, hủy khi dừng, thứ tự phát phím, capability raw XY, ghi/xóa cờ và tương thích cấu hình cũ. Phần giao thức đã đối chiếu với tài liệu HID++; **chưa kiểm chứng gesture từ chuyển động Lift thật đến hành động trên GNOME**.

## Kiểm chứng trên máy thật (0.9)

### Kiểm tra nút trực tiếp trong giao diện

1. Chọn **Thoát ứng dụng** ở bản cũ, chạy lại `./build/lift-control`.
2. Di chuyển Lift và bấm **Quét lại thiết bị** nếu chưa hiện tên chuột.
3. Bấm **Kiểm tra chuột** ở cột trái. Đây là lối tắt bật chế độ chỉ ghi sự kiện và bắt đầu đọc cả ba nút.
4. Nhấn hai nút hông và nhấn con lăn. Nhật ký hiện `BUTTONS` với tên nút, cùng `PRESS`/`RELEASE` của hành động dự kiến.
5. Nếu bật gesture, giữ nút đã chọn rồi di chuyển và nhả. Nhật ký có thêm `MOTION` và các phím của hành động gesture.
6. Bấm **Dừng kiểm tra** để khôi phục nút vật lý.

Chế độ kiểm tra không tạo thiết bị nhập ảo hoặc phát hành động ra desktop; chỉ chuyển tạm nút sang HID++ và ghi kết quả. Không tự kết nối lại hay khôi phục DPI trong chế độ này. Tùy chọn này không được lưu qua lần mở tiếp theo. Nhật ký giới hạn 200 dòng, log chuyển động được gộp tối đa khoảng 5 lần/giây.

### Thử hành động phím tắt thực tế

Dừng kiểm tra. Gán nút hông thành `Keyboard shortcut` với `Ctrl+A`, bật gán nút ở chế độ thường. Bấm **Thử phím tắt** bên trái, bấm vào ô văn bản trong hộp thoại rồi bấm nút hông trên Lift. Nếu hoạt động, văn bản được chọn toàn bộ và nhật ký hộp thoại hiện phím nhấn/nhả. Bước này cần người dùng bấm chuột thật; kiểm thử tự động Qt của hộp thoại không thay thế được việc kiểm chứng đó.

### Kiểm tra giao thức tự động trên Lift

```bash
./build/lift-control --verify-device
```

Cần dừng mọi phiên gán nút/kiểm tra trước. Lệnh yêu cầu đúng một Lift có unit ID, từ chối nút đã được quản lý, bật/tắt diversion và raw XY cho nút hông sau, đọc lại và so sánh trạng thái ban đầu. Không đổi DPI, ghép nối hoặc cờ persistent. Nếu lỗi giữa chừng, vẫn thử xóa hai cờ tạm; xem `restoreError` trong JSON. SIGINT/SIGTERM được trì hoãn đến khi thực hiện phần khôi phục; SIGKILL không thể bảo đảm khôi phục.

### Kiểm tra đường phát sự kiện qua kernel

```bash
./build/lift-control --verify-input
```

Chỉ mở event node của hai thiết bị uinput do chính phép thử tạo qua `UI_GET_SYSNAME`; không đọc hoặc grab bàn phím/chuột thật. Chỉ phát sự kiện sau khi grab thành công cả hai thiết bị thử, kiểm tra thứ tự phím tắt/media/nút chuột/pulse gesture và kiểm tra không còn phím giữ. Thiết bị thử bị hủy trong khi grab vẫn còn hiệu lực. Lệnh cần quyền đọc các event node thử; quyền `/dev/uinput` đơn thuần chưa đủ. Nếu thiếu quyền, dừng trước khi phát phím. Không tự cấp thêm quyền hệ thống.

Trong lượt kiểm chứng 0.9: `--verify-device` chưa chạy được vì Lift timeout; `--verify-input` bị chặn bởi quyền đọc event node thử. Hai trường hợp này được ghi nhận là chưa xác minh, không tính là đạt. Đã bổ sung kiểm thử rollback sau mất ACK, từ chối sửa phiên đang hoạt động và luồng UI lưu/mở lại cấu hình. Xem thêm `VALIDATION.md`.

## Profile theo ứng dụng GNOME (0.10)

Giao diện và xử lý chuột vẫn là C++/Qt. Một tiện ích GNOME Shell nhỏ bằng JavaScript chỉ gửi App ID đang được chọn (không gửi tiêu đề cửa sổ, nội dung hoặc phím gõ) qua session D-Bus. Tiện ích hiện khai báo hỗ trợ **GNOME Shell 46**, phù hợp Ubuntu 24.04; không khai báo tương thích các phiên bản khác.

### Thiết lập

1. Thoát bản cũ và mở bản mới. Bấm **Cài tiện ích chuyển profile GNOME**; thao tác cài/bật theo tài khoản người dùng, không cần sudo. Nếu GNOME chưa nhận tiện ích mới, đăng xuất/đăng nhập lại rồi bật **Lift Control application profiles** trong Extensions.
2. Mở ứng dụng muốn gán, quay về Lift Control và bấm **Thêm ứng dụng**. App ID gần nhất được điền sẵn khi tiện ích đã kết nối; có thể nhập ID như `firefox.desktop` hoặc `org.gnome.Terminal.desktop`.
3. Chọn profile ứng dụng trong danh sách, sửa nút/gesture và **Lưu cấu hình**. Profile mặc định được lưu riêng; DPI dùng chung và không đổi theo cửa sổ.
4. Bật **Tự chuyển nút/gesture theo ứng dụng**, rồi **Bật gán nút**. Ứng dụng chưa có profile dùng bộ mặc định của phiên.
5. Khi đang chạy, sửa nút/gesture rồi bấm **Áp dụng thay đổi**. **Xóa profile** xóa riêng ứng dụng được chọn, không xóa profile mặc định.

Khi bật chế độ theo ứng dụng, cả ba nút cấu hình đi qua xử lý phần mềm để duy trì phiên ngay cả khi profile mặc định giữ Back/Forward/Middle click. Chuyển profile gộp các thay đổi cửa sổ khoảng 300 ms, nhả các phím đang giữ và dừng/khôi phục phiên cũ trước khi mở phiên mới. Gesture đang dang dở bị hủy. Có thể có khoảng gián đoạn ngắn khi chuyển profile; chưa có chuyển nóng không gián đoạn. Nếu khôi phục phiên cũ lỗi, chế độ tự chuyển dừng để tránh ghi đè trạng thái chưa rõ.

Catalog lưu nguyên tử trong `app-profiles.json`, tối đa 100 profile, chỉ chấp nhận desktop App ID hợp lệ; lỗi đọc không thay thế catalog trong bộ nhớ. Khi mất tiện ích, chế độ đang chạy quay về bộ mặc định; lần bật mới yêu cầu tiện ích kết nối. Tự áp dụng lúc mở ứng dụng chờ tiện ích sẵn sàng nếu đã chọn chế độ theo ứng dụng.

Gói tiện ích nằm ở `build/extensions/lift-focus.zip` khi phát triển, hoặc `/usr/share/lift-control/extensions/lift-focus.zip` sau cài `.deb`. Có thể cài/bật thủ công:

```bash
gnome-extensions install --force build/extensions/lift-focus.zip
gnome-extensions enable lift-focus@lift-control.local
```

Tắt/gỡ qua ứng dụng Extensions hoặc `gnome-extensions disable lift-focus@lift-control.local` và `gnome-extensions uninstall lift-focus@lift-control.local`.

Kiểm thử mới: catalog và fallback DPI, UI lưu profile ứng dụng không đè mặc định, D-Bus riêng mô phỏng thay đổi ứng dụng/mất service, vòng đời enable/disable của extension bằng mock. **Chưa kiểm chứng chuyển profile đầu cuối trên GNOME/Wayland thật.** Tiện ích không được tự cài hoặc bật bởi quy trình build/test.

## Sửa lỗi ổn định (0.10.1)

- Hủy tự chuyển profile khi đang đợi đọc thiết bị không để các ô chỉnh cấu hình bị khóa sau đó. Cả nút Dừng và bỏ chọn tự chuyển đều hủy trạng thái chờ.
- Gom điều kiện bật/tắt nút giao diện vào một nơi: ngăn Lưu/Đặt lại/chỉnh profile trong lúc đang ghi DPI hoặc chuyển phiên; nút Dừng vẫn dùng được khi chờ chuyển.
- Khi tiện ích GNOME mất kết nối, dòng trạng thái giữ thông báo mất kết nối, không bị sự kiện app rỗng ghi đè thành Profile mặc định.
- Nếu một lần mất kết nối không xác nhận được việc khôi phục nút, lỗi được giữ lại khi người dùng hủy chờ. Chỉ xóa lỗi cũ sau khi có phiên mới thật sự hoạt động và kết thúc với khôi phục thành công.

Bổ sung kiểm thử hồi quy cho hủy khi probe đang chạy, tắt tự chuyển khi chờ, trạng thái GUI khi D-Bus service biến mất và lỗi khôi phục nút qua nhiều lần retry. 13 bộ kiểm tra tự động đạt; các kiểm chứng vật lý còn lại trong VALIDATION.md vẫn chưa được thay thế bằng kết quả tự động.

## Nút DPI gần con lăn (0.11)

Bổ sung nút thứ tư **Nút DPI gần con lăn**, HID++ control ID `0x00FD` (DPI Switch), đã có trong bảng capability Lift đọc ở các phiên trước nhưng bị thiếu trên giao diện.

Mặc định **Native DPI**: giữ nguyên chức năng gốc và không divert nút này, kể cả khi bật profile ứng dụng. Có thể đổi sang hành động media, nhấn giữa, Back/Forward, phím tắt hoặc Disabled, rồi Lưu và Bật gán nút như các nút khác. Chế độ Kiểm tra chuột cũng nhận nút này nếu capability cho phép.

Có thể chọn nút này làm nút gesture nếu thiết bị báo raw XY. Khi dùng nó cho gesture, Native DPI không có sự kiện bàn phím/chuột tương ứng để phát lại khi nhấn thả tại chỗ; hãy chọn hành động khác nếu cần tap fallback. Bản này chưa có tùy chọn phần mềm chuyển qua danh sách mức DPI bằng nút nhấn.

Cấu hình ghi mới version 4, đọc version 1–3 với nút DPI giữ Native DPI. Kiểm thử bổ sung đảm bảo chức năng gốc không bị chiếm khi bật profile ứng dụng, remap/phím tắt cho nút thứ tư và lưu/khôi phục từ giao diện. Chưa có kết quả nhấn nút DPI thật trong lượt bổ sung này.

## Chỉnh cấu hình khi đang chạy và giao diện sáng/tối (0.12)

Các ô nút con lăn, hai nút hông, nút DPI và gesture tiếp tục chỉnh được khi đang gán nút. Thay đổi trên biểu mẫu chưa tác động ngay đến phiên đang chạy. Bấm **Áp dụng thay đổi** để chụp lại biểu mẫu, kiểm tra hợp lệ, nhả phím/khôi phục phiên cũ, quét lại đúng thiết bị, lưu profile rồi bật cấu hình mới. Có thể bấm **Hủy áp dụng thay đổi** khi đang chờ. Nếu khôi phục lỗi, mất thiết bị hoặc unit ID thay đổi, không bật phiên mới; việc lưu của lượt áp dụng đó chưa được thực hiện.

Nút **Lưu cấu hình** vẫn chỉ lưu biểu mẫu. **Áp dụng thay đổi** vừa lưu vừa áp dụng. Khi trả mọi nút về chức năng native và không dùng gesture, áp dụng sẽ kết thúc phiên phần mềm và giữ chức năng gốc. Trong chế độ profile ứng dụng, profile đang được chọn trong ô biên tập được lưu; cấu hình đang có hiệu lực được chọn lại theo ứng dụng hiện tại. Việc chuyển profile khác và chỉnh DPI vẫn cần dừng phiên trước; DPI có nút áp dụng riêng.

Mục **Giao diện** bên trái có **Sáng** và **Tối**, mặc định **Sáng** cho cấu hình chưa có lựa chọn. Lựa chọn được lưu trong QSettings và áp dụng ngay cho cửa sổ, menu và hộp thoại; đổi giao diện không thay đổi cấu hình chuột. Không có chế độ tự theo hệ thống trong bản này.

Kiểm thử hồi quy kiểm tra mở các ô gán nút khi phiên được bật, chụp cấu hình chờ, hủy/lỗi trước khi lưu, từ chối thiết bị khác, mặc định sáng và lưu/khôi phục chế độ tối. Đã render và xem cả hai chế độ. Chuyển cấu hình trong khi bấm nút Lift thật vẫn cần kiểm chứng thủ công trên máy người dùng.

### Thay đổi 0.13

Bỏ quét định kỳ gây nhấp nháy và khóa biểu mẫu. Dò thiết bị theo sự kiện udev/resume, thử lại tối đa 6 lần khi chưa tìm thấy chuột. Nút chuyển Sáng/Tối dạng thanh trượt, có biểu tượng và chuyển động; mặc định sáng, nhớ lựa chọn.

### 0.13.4 — gộp thao tác lưu và áp dụng

Chỉ còn một nút **Lưu và áp dụng** cho cấu hình nút/gesture: lưu và bắt đầu gán khi chưa chạy, hoặc khôi phục phiên cũ rồi cập nhật khi đang chạy. Nếu chưa kết nối Lift, lưu và báo rõ chưa áp dụng. DPI vẫn có nút áp dụng riêng.

## Cấp quyền Lift Bluetooth (046d:b031)

Nếu `--probe` báo Permission denied khi kết nối Bluetooth, cài quy tắc dành riêng cho Lift Bluetooth:

```bash
sudo install -m 0644 packaging/70-lift-control-bluetooth.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
```

Ngắt rồi kết nối lại Lift trong Bluetooth, di chuyển chuột, sau đó Quét lại thiết bị và Lưu và áp dụng. Không chạy GUI bằng sudo. Quy tắc dùng ACL phiên cục bộ, không mở quyền cho mọi người. Để gỡ: xóa `/etc/udev/rules.d/70-lift-control-bluetooth.rules`, reload và kết nối lại.
