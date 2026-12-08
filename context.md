# CONTEXT & ARCHITECTURE — TRẠM BARIE THÔNG MINH (NHÓM 23)

**Thành viên phụ trách:** Đặng Nhật Minh (MSSV: 24127077)
**Phạm vi:** 4 chức năng được phân công (`ID 2`, `ID 5`, `ID 6`, `ID 9`)
**Đồng đội tích hợp :** Phan Văn Bá Đạt (`ID 1` IR, `ID 3` LCD+Nút nhấn, `ID 4` BH1750, `ID 7` ui_toast nâng cao, `ID 8` Gmail SMTP)

---

## 1. Tóm tắt 4 yêu cầu chức năng của Đặng Nhật Minh

|    ID    | Phân loại  | Thành phần                                                           | Mô tả kỹ thuật & Quy tắc chốt                                                                                                                                                                                                                                                                                                                                        |
| :------: | :--------- | :------------------------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **ID 2** | **YCCB 2** | Động cơ **Servo SG90** (`PWM D7 / GPIO13`)                           | **Chỉ có 1 nút duy nhất `"MỞ CỔNG (90°)"`** trên Dashboard (loại bỏ nút đóng thủ công). Khi bấm, kiểm tra `parking_status`: nếu đang `"RED"` (đầy bãi `1/1`) thì khóa lệnh và hiện cảnh báo; nếu `"GREEN"` thì publish `{"servo": 90}` lên `tram/ctrl/servo`. Lệnh đóng `{"servo": 0}` sẽ do cảm biến hồng ngoại `IR` (`ID 1`) tự động gửi khi xe đi qua (`1 -> 0`). |
| **ID 5** | **YCNC 3** | **Module LED RGB 5050** (`D3 / GPIO0` = Đỏ, `D8 / GPIO15` = Xanh lá) | 2 nút trên Dashboard: **`ĐÈN ĐỎ – DỪNG`** (bãi đầy `1/1`, publish `{"led": "RED"}`) và **`ĐÈN XANH – CHO QUA`** (bãi trống `0/1`, publish `{"led": "GREEN"}`) lên topic `tram/ctrl/led`. Lưu trạng thái vào Node-RED Flow Context (`parking_status`).                                                                                                                |
| **ID 6** | **YCNC 4** | **ThingSpeak IoT Cloud**                                             | Subscribe `tram/sensor/lux` và `tram/sensor/ir`, gom với `parking_status` (`1` = đầy, `0` = trống), giới hạn tốc độ **15 giây/lần** (Rate Limit), gửi qua `HTTP GET` lên ThingSpeak (`field1 = lux`, `field2 = busy`).                                                                                                                                               |
| **ID 9** | **YCNC 9** | **Supabase (PostgreSQL)**                                            | Trang **Đăng ký** & **Đăng nhập** trên Tab 1 của Node-RED Dashboard. Giao tiếp qua Supabase REST API (`POST /rest/v1/users` và `GET /rest/v1/users`). Đăng nhập thành công tự động chuyển sang Tab 2 điều khiển bằng `ui_ui_control`.                                                                                                                                |

---

## 2. Hợp đồng giao tiếp MQTT (MQTT Contract)

- **Broker:** `broker.hivemq.com` (Port `1883`, không TLS cho test nhanh trên ESP8266).
- **Topics Subscribe bởi ESP8266 (Minh phụ trách):**
  - `tram/ctrl/servo` -> Payload: `{"servo": 90}` (mở) hoặc `{"servo": 0}` (đóng tự động từ IR).
  - `tram/ctrl/led` -> Payload: `{"led": "RED"}` hoặc `{"led": "GREEN"}`.
- **Topics Publish từ ESP8266 (Đạt phụ trách, Minh đọc cho ThingSpeak):**
  - `tram/sensor/ir` -> Payload: `{"ir": 1}` (có xe) / `{"ir": 0}` (trống).
  - `tram/sensor/lux` -> Payload: `{"lux": 350.5}`.

---

## 3. Sơ đồ nối chân phần cứng (ESP8266 NodeMCU)

- **Servo SG90 (`ID 2`):** Dây Cam (`Signal`) -> `D7 (GPIO13)`, Dây Đỏ -> `Vin (5V)`, Dây Nâu -> `GND`.
- **LED RGB 5050 (`ID 5` - Cathode chung `-`):** Kênh `R` -> `D3 (GPIO0)`, Kênh `G` -> `D8 (GPIO15)`, Chân `-` -> `GND`.

---

## 4. Cấu trúc thư mục dự án

```text
Tram_Barie_Nhom23_DangNhatMinh/
├── context.md                          # File ngữ cảnh cho Antigravity IDE
├── README.md                           # Hướng dẫn chạy & kiểm thử từng bước
├── .env.example                        # Mẫu biến cấu hình (WiFi, Supabase, ThingSpeak)
├── database/
│   └── supabase_schema.sql             # SQL tạo bảng users trên Supabase
├── node-red/
│   └── flow_dang_nhat_minh.json        # Flow Node-RED (đã kèm sẵn nút Inject giả lập test)
├── firmware/
│   └── esp8266_minh_only/
│       ├── config.h                    # Cấu hình WiFi & MQTT cho ESP8266
│       └── esp8266_minh_only.ino       # Code nạp ESP8266 (Servo + LED RGB)
└── docs/
    └── mqtt_api_contract.json          # Chuẩn JSON giữa các thành phần
```

## 5. Hướng dẫn cho Antigravity Agent

- Không thay đổi tên các MQTT topic (`tram/ctrl/servo`, `tram/ctrl/led`, `tram/sensor/ir`, `tram/sensor/lux`).
- Không thêm nút "Đóng cổng" thủ công trên UI; giữ đúng thiết kế 1 nút `MỞ CỔNG` duy nhất.
- Khi cần chỉnh sửa mật khẩu/key, đọc cấu trúc từ `.env.example` và không commit key thật lên GitHub.
