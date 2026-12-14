# TRẠM BARIE THÔNG MINH — NHÓM 23 

## 1. Tổng quan 4 chức năng
- **ID 2 (Servo SG90):** Duy nhất 1 nút `MỞ CỔNG` (90°), tự động đóng (0°) khi xe đi qua cảm biến `IR`.
- **ID 5 (LED RGB 5050):** Điều khiển trạng thái bãi (`ĐÈN ĐỎ – DỪNG` / `ĐÈN XANH – CHO QUA`).
- **ID 6 (ThingSpeak):** Đẩy dữ liệu `Lux` và `Busy` lên Cloud theo giới hạn **15s/lần**.
- **ID 9 (Xác thực & Dự phòng):** Supabase Auth + OTP Email 6 số khi đăng ký + SQLite backup (`database/tram_barie_backup.db`) + cơ chế chiếm phiên (đếm ngược 10s buộc đăng xuất thiết bị cũ) & cảnh báo bảo mật Gmail SMTP.


## 2. Tài liệu tham khảo thêm
- `context.md` — Ngữ cảnh kiến trúc & quy tắc hệ thống
- `docs/mqtt_api_contract.json` — Chuẩn MQTT topic & payload JSON
- `docs/cau_hoi_hoc_thuat_bao_ve.md` — Câu hỏi học thuật bảo vệ đồ án
- `docs/prompts_su_dung.md` — Tổng hợp prompt đã sử dụng

## 3. Chạy Node-RED
- Cài Node.js và npm, sau đó cài Node-RED bằng `npm install -g node-red`.
- Chạy `start_nodered.cmd` để nạp flow. Nếu vừa cài Node-RED mà Windows chưa nhận lệnh, hãy mở terminal mới rồi chạy lại.

## 4. Cấu hình Wi-Fi cho ESP8266
- Thông tin Wi-Fi nằm trong `code/personalGarage/personalGarage_secrets.h`, là file local được Git bỏ qua.
- Khi clone project mới, sao chép `code/personalGarage/personalGarage_secrets.example.h` thành `code/personalGarage/personalGarage_secrets.h` rồi điền SSID và mật khẩu thật. Không commit file secrets.
