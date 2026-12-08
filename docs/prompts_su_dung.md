# BỘ PROMPT MẪU SỬ DỤNG HỆ THỐNG — TRẠM BARIE NHÓM 23 (ĐẶNG NHẬT MINH)

Copy và dán trực tiếp các prompt dưới đây vào Antigravity Agent khi cần sử dụng.

---

## 1. Prompt khởi chạy & kiểm tra nhanh trước giờ Demo / Chấm bài
```text
Đọc file context.md và kiểm tra trạng thái hệ thống Trạm Barie Nhóm 23:
1. Kiểm tra file .env, xác nhận kết nối Supabase (bảng public.users và public.sensor_logs), ThingSpeak và SQLite backup (database/tram_barie_backup.db).
2. Khởi chạy Node-RED bằng start_nodered.cmd nếu chưa chạy, xác nhận kết nối mqtt://broker.hivemq.com:1883 và mở giao diện tại http://127.0.0.1:1880/ui/.
3. Chạy test nhanh các chức năng: Đăng nhập admin/123456, Đèn Đỏ khóa nút Mở cổng & lưu lịch sử, Đèn Xanh, Mở cổng, và giả lập IR (1 -> 0) tự động đóng Barie.
```

---

## 2. Prompt ghép tích hợp phần cứng & phần mềm ở Tuần 11 (với Phan Văn Bá Đạt)
```text
Đọc file context.md và docs/mqtt_api_contract.json. Bây giờ nhóm mình ghép phần của Đạt vào hệ thống Trạm Barie:
- Giữ nguyên tên các MQTT topic: tram/ctrl/servo, tram/ctrl/led, tram/sensor/ir, tram/sensor/lux.
- Giữ nguyên thiết kế 1 nút MỞ CỔNG duy nhất (không thêm nút đóng thủ công) và cơ chế chỉ 1 tài khoản truy cập trên 1 thiết bị.
- Ghép phần Gmail SMTP (ID 8) của Đạt vào khung "CẢNH BÁO EMAIL (GMAIL SMTP)" trên Dashboard để hiển thị email nhận, trạng thái cảnh báo và lần gửi gần nhất khi có sự cố.
- Kiểm tra không xung đột chân GPIO khi gộp code firmware/esp8266_minh_only/esp8266_minh_only.ino với code cảm biến IR, BH1750, LCD 1602 của Đạt.
```

---

## 3. Prompt kiểm tra dữ liệu Cloud (Supabase + ThingSpeak)
```text
Kiểm tra toàn bộ dữ liệu Cloud hiện tại của Trạm Barie:
1. Truy vấn bảng public.users và public.sensor_logs trên Supabase theo cấu hình trong .env, đối chiếu với bảng sensor_logs trong SQLite backup (database/tram_barie_backup.db).
2. Kiểm tra kênh ThingSpeak (THINGSPEAK_CHANNEL_ID) xem các bản ghi gần nhất (field1=lux, field2=busy) đã đồng bộ đúng chưa.
3. Nếu thiếu bản ghi hoặc bảng sensor_logs chưa đồng bộ, hãy đồng bộ và báo kết quả chi tiết.
```

---

## 4. Prompt sửa nhanh hoặc mở rộng giao diện Dashboard
```text
Đọc file context.md. Hãy chỉnh sửa giao diện Node-RED Dashboard trong node-red/flow_dang_nhat_minh.json (giữ nguyên cấu trúc responsive cho cả máy tính và điện thoại, giữ nguyên 1 nút MỞ CỔNG duy nhất và khóa phiên 1 tài khoản/1 thiết bị):
- [Mô tả thay đổi bạn muốn ở đây, ví dụ: đổi logo, thêm biểu đồ lux theo thời gian, hoặc đổi màu sắc thẻ...]
Sau khi sửa, khởi động lại Node-RED và kiểm tra trực tiếp trên http://127.0.0.1:1880/ui/.
```
