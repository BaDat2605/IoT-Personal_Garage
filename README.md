# TRẠM BARIE THÔNG MINH — NHÓM 23 (ĐẶNG NHẬT MINH)

## 1. Tổng quan 4 chức năng
- **ID 2 (Servo SG90):** Duy nhất 1 nút `MỞ CỔNG` (90°), tự động đóng (0°) khi xe đi qua cảm biến `IR`.
- **ID 5 (LED RGB 5050):** Điều khiển trạng thái bãi (`ĐÈN ĐỎ – DỪNG` / `ĐÈN XANH – CHO QUA`).
- **ID 6 (ThingSpeak):** Đẩy dữ liệu `Lux` và `Busy` lên Cloud theo giới hạn **15s/lần**.
- **ID 9 (Xác thực & Dự phòng):** Supabase Auth + OTP Email 6 số khi đăng ký + SQLite backup (`database/tram_barie_backup.db`) + cơ chế chiếm phiên (đếm ngược 10s buộc đăng xuất thiết bị cũ) & cảnh báo bảo mật Gmail SMTP.

## 2. Cài đặt nhanh (4 bước)
1. **Supabase:** Mở SQL Editor trên Supabase Dashboard, chạy `database/supabase_schema.sql` (tạo sẵn `admin` / `123456`, email `dangminh15052006@gmail.com`).
2. **Cấu hình `.env`:** Copy `.env.example` thành `.env`, điền key Supabase, ThingSpeak (`field1 = Lux`, `field2 = Busy`), và tùy chọn `GMAIL_USER` / `GMAIL_APP_PASSWORD` *(nếu chưa cấu hình Gmail SMTP, OTP đăng ký tự động chạy ở chế độ Demo)*.
3. **Chạy Node-RED:** Mở `start_nodered.cmd` -> truy cập `http://127.0.0.1:1880/ui/` (Dashboard) và `http://127.0.0.1:1880/` (Flow + các nút Inject `[TEST]`). *Lưu ý: `uiHost: "127.0.0.1"` khóa truy cập từ mạng LAN.*
4. **Firmware ESP8266:** Mở `firmware/esp8266_minh_only/esp8266_minh_only.ino`, chỉnh WiFi/MQTT trong `config.h` và nạp cho NodeMCU (**Servo** `D7`, **LED RGB** `D3` Đỏ / `D8` Xanh).

## 3. Tài liệu tham khảo thêm
- `context.md` — Ngữ cảnh kiến trúc & quy tắc hệ thống
- `docs/mqtt_api_contract.json` — Chuẩn MQTT topic & payload JSON
- `docs/cau_hoi_hoc_thuat_bao_ve.md` — Câu hỏi học thuật bảo vệ đồ án
- `docs/prompts_su_dung.md` — Tổng hợp prompt đã sử dụng
