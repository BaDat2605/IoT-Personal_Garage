# BỘ CÂU HỎI HỌC THUẬT & PHẢN BIỆN BẢO VỆ ĐỒ ÁN IOT
**Đề tài:** Hệ thống Trạm Barie & Cổng Kiểm Soát Ra Vào Thông Minh (Nhóm 23)  
**Sinh viên phụ trách:** Đặng Nhật Minh (MSSV: `24127077`)  
**Phạm vi mã nguồn:** `ID 2` (Servo SG90), `ID 5` (LED RGB 5050), `ID 6` (ThingSpeak IoT Cloud), `ID 9` (Supabase + SQLite Backup)

---

## PHẦN 1: KIẾN TRÚC TỔNG THỂ & GIAO THỨC MQTT

### Câu 1: Tại sao nhóm chọn giao thức MQTT thay vì HTTP Polling để ESP8266 giao tiếp với Node-RED?
- **Trả lời chuẩn:**
  - **Nhẹ & tiết kiệm tài nguyên:** Header MQTT tối giản (chỉ từ 2 byte), rất phù hợp với vi điều khiển giới hạn RAM/CPU như ESP8266 (`NodeMCU ESP-12E`).
  - **Độ trễ thấp (Real-time):** Mô hình Publish/Subscribe giữ kết nối TCP liên tục tới Broker (`broker.hivemq.com:1883`), nên khi người dùng bấm **`MỞ CỔNG`** hoặc đổi màu **`ĐÈN ĐỎ / XANH`** trên Web Dashboard, ESP8266 nhận được gần như tức thì qua `mqttCallback()`, không bị trễ hay tốn băng thông như HTTP Polling.
  - **Tách rời thành phần (Decoupling):** ESP8266 không cần biết IP của máy chạy Node-RED và ngược lại; cả hai chỉ cần thống nhất tên topic theo [mqtt_api_contract.json](file:///D:/HCMUS/IOT/pro/docs/mqtt_api_contract.json), rất thuận tiện khi ghép phần cứng giữa các thành viên.

### Câu 2: Trong các node `mqtt out` (`tram/ctrl/servo`, `tram/ctrl/led`), tại sao lại cấu hình `retain = false` và `QoS = 0`? Nếu bật `retain = true` cho `tram/ctrl/servo` thì chuyện gì sẽ xảy ra?
- **Trả lời chuẩn:**
  - **Lý do đặt `retain = false` cho lệnh điều khiển Barie:** Nếu bật `retain = true`, MQTT Broker sẽ lưu lại bản tin cuối cùng (ví dụ `{"servo": 90}` — lệnh mở cổng). Khi ESP8266 mất điện hoặc khởi động lại và `subscribe("tram/ctrl/servo")`, nó sẽ nhận lại lệnh mở cũ và **tự động nâng thanh chắn lên ngoài ý muốn**, gây mất an toàn. Việc đặt `retain = false` kết hợp khởi tạo `barieServo.write(0)` trong `setup()` đảm bảo trạm luôn ở trạng thái đóng an toàn khi mới cấp nguồn.
  - **Về `QoS = 0`:** Phù hợp cho bài toán điều khiển thời gian thực trên mạng LAN/WiFi ổn định (tốc độ nhanh, ít overhead). Nếu triển khai thực tế cần đảm bảo gói tin không thất lạc, có thể nâng lên `QoS = 1` (At least once) với điều kiện xử lý trùng lặp (idempotent) — ở đây `{"servo": 90}` hay `{"led": "RED"}` vốn là lệnh gán trạng thái tuyệt đối nên nhận 2 lần vẫn cho cùng một kết quả.

### Câu 3: Giải thích luồng dữ liệu từ lúc người dùng bấm nút trên Web đến khi Servo SG90 quay hoặc LED RGB đổi màu.
- **Trả lời chuẩn:**
  1. Trên Node-RED Dashboard (`ui_template`), thao tác bấm nút gửi sự kiện (`ui_action`) qua `scope.send(...)` tới `Router sự kiện UI`.
  2. Function kiểm tra điều kiện (`logged_user`, `parking_status`), đóng gói JSON chuẩn (`{"servo": 90}` hoặc `{"led": "RED"}`) rồi đẩy qua node `mqtt out` lên Broker `broker.hivemq.com:1883` (`tram/ctrl/servo` hoặc `tram/ctrl/led`).
  3. Trên ESP8266, `client.loop()` duy trì kết nối và gọi `mqttCallback(topic, payload, length)` khi có gói tin tới.
  4. `deserializeJson(doc, rawMsg)` giải mã JSON bằng `ArduinoJson`; kiểm tra đúng topic và khóa `"servo"` / `"led"` rồi xuất xung PWM (`barieServo.write(angle)`) tại `D7` hoặc ghi mức logic (`digitalWrite`) tại `D3`, `D8`.

---

## PHẦN 2: PHẦN CỨNG ESP8266, SERVO SG90 (ID 2) & LED RGB 5050 (ID 5)

### Câu 4: Tại sao Servo SG90 cấp nguồn từ chân `Vin (5V)` chứ không lấy từ chân `3.3V` của NodeMCU, trong khi dây tín hiệu (Cam) nối vào `D7 (GPIO13)` chỉ có mức logic `3.3V`?
- **Trả lời chuẩn:**
  - **Về nguồn:** Servo SG90 hoạt động ổn định ở điện áp `4.8V – 6V` và dòng đỉnh khi có tải/khởi động có thể lên tới vài trăm mA. Chân `3.3V` của NodeMCU đi qua IC ổn áp `AMS1117-3.3` công suất nhỏ, nếu kéo dòng từ Servo sẽ gây sụt áp làm **reset ESP8266** liên tục. Chân `Vin` lấy trực tiếp nguồn `5V` từ cổng USB nên đủ áp và dòng hơn (trong thực tế nếu tải nặng còn dùng nguồn 5V ngoài và nối chung `GND`).
  - **Về tín hiệu PWM:** Mạch điều khiển bên trong Servo SG90 nhận diện mức logic cao (`V_IH`) từ khoảng `2.0V – 2.5V` trở lên, nên xung PWM `3.3V` từ chân `D7 (GPIO13)` vẫn kích chính xác độ rộng xung (`~0.5ms – 2.5ms`, tần số `50Hz`) tương ứng góc `0° – 180°`.

### Câu 5: Trong code [config.h](file:///D:/HCMUS/IOT/pro/firmware/esp8266_minh_only/config.h), LED RGB 5050 nối vào `D3 (GPIO0)` và `D8 (GPIO15)`. Hai chân này có lưu ý phần cứng đặc biệt gì trên ESP8266?
- **Trả lời chuẩn (câu hỏi ăn điểm cao):**
  - `GPIO0 (D3)` và `GPIO15 (D8)` là **chân cấu hình chế độ khởi động (Boot Strapping Pins)** của ESP8266:
    - Lúc cấp nguồn/reset, `GPIO0` phải ở mức **HIGH** (nếu bị kéo xuống LOW thì ESP8266 vào chế độ nạp firmware UART chứ không chạy chương trình).
    - Lúc cấp nguồn/reset, `GPIO15` phải ở mức **LOW** (nếu bị kéo lên HIGH thì ESP8266 không boot từ Flash).
  - Với module LED RGB Cathode chung (`-` nối `GND`), khi chưa `pinMode(..., OUTPUT)`:
    - Cần mắc **điện trở hạn dòng** (`220Ω – 330Ω`) cho từng kênh `R`, `G` để vừa bảo vệ LED/GPIO vừa tránh sụt áp mạnh trên chân `GPIO0`.
    - Nếu dùng `GPIO15 (D8)` ở chế độ Active-HIGH (`digitalWrite(LED_G_PIN, HIGH)` để bật đèn), mạch LED kéo về `GND` qua điện trở giúp `GPIO15` giữ mức thấp lúc boot nên khởi động an toàn; ngược lại nếu dùng LED Anode chung (`+` nối `3.3V/5V`) thì tuyệt đối không gắn vào `GPIO15` vì sẽ kéo chân này lên HIGH làm chip treo lúc boot.
  - Ngoài ra, có thể đổi sang chân GPIO thông thường (`GPIO12/D6`, `GPIO14/D5`, `GPIO4/D2`...) nếu không bị trùng linh kiện khác.

### Câu 6: Trong hàm `loop()` của [esp8266_minh_only.ino](file:///D:/HCMUS/IOT/pro/firmware/esp8266_minh_only/esp8266_minh_only.ino), tại sao lại dùng `millis()` để reconnect MQTT mỗi `3000ms` thay vì gọi `delay(3000)`?
- **Trả lời chuẩn:**
  - `delay(3000)` làm vi điều khiển **đứng hoàn toàn (blocking)** trong 3 giây: không xử lý WiFi nền, có nguy cơ kích hoạt **Watchdog Timer (WDT reset)** trên ESP8266, và bỏ lỡ/trễ phản hồi nếu cần kết hợp đọc cảm biến hoặc nút nhấn vật lý trong `loop()`.
  - Dùng kiểm tra chênh lệch thời gian không chặn (`if (now - lastReconnectAttempt > 3000)`) giúp vòng lặp `loop()` luôn thông thoáng.

### Câu 7: Hàm `constrain(angle, 0, 180)` và `StaticJsonDocument<256>` trong `mqttCallback()` có tác dụng gì?
- **Trả lời chuẩn:**
  - `constrain(angle, 0, 180)` bảo vệ cơ khí cho Servo SG90 (chỉ quay trong giới hạn vật lý `0° – 180°`), phòng trường hợp nhận bản tin JSON sai hoặc bị can thiệp gửi góc âm hoặc `> 180`.
  - `StaticJsonDocument<256>` cấp phát tĩnh `256 byte` trên stack thay vì cấp phát động (`DynamicJsonDocument` trên heap), giúp tránh phân mảnh bộ nhớ (heap fragmentation) khi ESP8266 chạy liên tục 24/7.

---

## PHẦN 3: LOGIC ĐIỀU KHIỂN TRÊN NODE-RED (ID 2 & ID 5)

### Câu 8: Tại sao trên Dashboard chỉ thiết kế **1 nút `MỞ CỔNG` duy nhất** mà không có nút "Đóng cổng" thủ công?
- **Trả lời chuẩn:**
  - Theo yêu cầu nghiệp vụ `ID 2 (YCCB 2)`, thanh chắn chỉ mở khi người vận hành xác nhận cho xe qua (khi đèn Xanh), và **tự động hạ về `0°`** ngay khi cảm biến hồng ngoại `IR` (`ID 1`) xác nhận xe đã đi qua hoàn toàn.
  - Thiết kế 1 nút giúp **chống quên đóng cổng** (tránh xe lạ đi theo sau) và **tránh đóng nhầm** làm thanh chắn đập xuống nóc xe khi xe chưa ra khỏi vùng cổng.

### Câu 9: Trong node `Tự động đóng Barie qua IR (1 -> 0)`, tại sao phải bắt **sườn xuống (`prevIr === 1 && irVal === 0`)** kết hợp `barie_state === 'OPEN'`, mà không đóng ngay khi nhận `ir === 0`?
- **Trả lời chuẩn (rất thực tế):**
  - Khi thanh chắn vừa được mở (`90°`) để chuẩn bị cho xe chạy qua, nếu lúc đó xe vẫn chưa chạm tới tia hồng ngoại thì cảm biến IR đang trả về `0` (trống). Nếu lập trình "cứ thấy `ir === 0` là đóng", cổng sẽ **đóng sập lại ngay lập tức trước khi xe kịp qua**.
  - Do đó phải lưu trạng thái trước đó (`flow.get('last_ir')`) để phát hiện đúng chu trình:
    1. `ir: 0 -> 1`: Xe bắt đầu đi vào vùng cảm biến chắn tia hồng ngoại.
    2. `ir: 1 -> 0` (sườn xuống) **và** `barie_state === 'OPEN'`: Xe đã đi qua khỏi cổng hoàn toàn -> mới tự động publish `{"servo": 0}` để đóng cổng.

### Câu 10: Khi bấm `ĐÈN ĐỎ – DỪNG`, hệ thống khóa nút `MỞ CỔNG` bằng cách nào? Nếu người dùng cố tình sửa HTML/DevTools để kích hoạt lại nút ở trình duyệt thì có mở cổng được không?
- **Trả lời chuẩn:**
  - Hệ thống khóa an toàn theo **2 lớp (Frontend + Backend)**:
    1. **Lớp giao diện (UI):** Khi `state.led === 'RED'`, nút `MỞ CỔNG` bị gán `ng-disabled="state.led === 'RED'"` và chuyển sang màu xám (`is-disabled`), không cho thao tác.
    2. **Lớp xử lý Node-RED (Backend):** Trong function `Kiểm tra & Gửi Lệnh Mở Barie [ID 2]`, luôn kiểm tra `flow.get('parking_status') === 'RED'` (và `flow.get('logged_user')`) trước khi xuất bản tin ra `mqtt out`. Do đó dù gửi request trực tiếp từ trình duyệt hay DevTools, Node-RED vẫn chặn lệnh và trả cảnh báo.

---

## PHẦN 4: LƯU TRỮ CLOUD THINGSPEAK (ID 6)

### Câu 11: Tại sao trong luồng ThingSpeak lại phải có node `Rate Limit 15s/lần` (`drop: true`) và gom chung `lux` với `busy` vào 1 request?
- **Trả lời chuẩn:**
  - **Giới hạn của ThingSpeak:** Tài khoản miễn phí của ThingSpeak giới hạn chu kỳ cập nhật tối thiểu **15 giây giữa 2 lần gửi liên tiếp** cho cùng 1 Channel. Nếu gửi nhanh hơn, API trả về `0` và bỏ qua bản ghi.
  - **Tùy chọn `drop: true`:** Trong thời gian chờ 15s, nếu cảm biến gửi dữ liệu liên tục thì bỏ bớt bản tin trung gian để không bị ứ đọng hàng đợi (queue) gây trễ dữ liệu mới nhất.
  - **Gom `field1 = lux` và `field2 = busy` trong 1 HTTP GET:** Nếu tách làm 2 request riêng (`field1` rồi `field2`), request thứ 2 sẽ bị ThingSpeak từ chối vì nằm trong khoảng 15s của request thứ 1. Gom chung vào Node-RED Flow Context (`ts_lux`, `parking_status`) đảm bảo mỗi `Entry` trên ThingSpeak có đủ cả hai trường dữ liệu tại cùng thời điểm.

### Câu 12: Nếu cảm biến `tram/sensor/lux` gửi dữ liệu liên tục mỗi 2 giây, còn đèn LED chuyển Đỏ/Xanh thì biểu đồ ThingSpeak cập nhật như thế nào?
- **Trả lời chuẩn:**
  - Khi `tram/sensor/lux` gửi mới, `fn_prep_ts_mf` lưu `ts_lux` vào Flow Context và đọc `parking_status` hiện tại (`RED -> 1`, `GREEN -> 0`). Node `delay_ts_mf` chỉ cho phép 1 gói đi qua mỗi 15 giây để gọi `https://api.thingspeak.com/update?api_key=...&field1={lux}&field2={busy}`.
  - Khi thành công, ThingSpeak trả về số thứ tự bản ghi (`Entry #1`, `#2`, ...), Node-RED lưu lại để hiển thị trên bảng `LỊCH SỬ CLOUD (THINGSPEAK)`.

---

## PHẦN 5: XÁC THỰC SUPABASE (ID 9), SQLITE BACKUP & BẢO MẬT

### Câu 13: Tại sao dự án dùng Supabase (PostgreSQL) nhưng lại có thêm file SQLite backup (`tram_barie_backup.db`)? Cơ chế chuyển đổi dự phòng hoạt động ra sao?
- **Trả lời chuẩn:**
  - **Supabase (PostgreSQL):** Đóng vai trò CSDL chính trên Cloud, cho phép truy cập qua REST API chuẩn (`PostgREST`), dữ liệu tập trung và dễ theo dõi từ nhiều máy.
  - **SQLite Backup (`node:sqlite`):** Đóng vai trò **dự phòng cục bộ (Local Failover)**. Trong trường hợp mất Internet, Supabase bảo trì hoặc lỗi mạng khi bảo vệ đồ án, Node-RED tự động chuyển sang đọc/ghi bảng `users` trong [tram_barie_backup.db](file:///D:/HCMUS/IOT/pro/database/tram_barie_backup.db). Khi Supabase hoạt động lại, mỗi lần đăng nhập/đăng ký thành công qua Supabase cũng tự đồng bộ (`INSERT OR REPLACE`) tài khoản đó về SQLite để dữ liệu dự phòng luôn mới.

### Câu 14: (Câu hỏi xoáy bảo mật) Tại sao trong [supabase_schema.sql](file:///D:/HCMUS/IOT/pro/database/supabase_schema.sql) lại tắt `Row Level Security (RLS)` và lưu mật khẩu dạng `plain text`? Làm sao để bảo mật hơn khi triển khai thực tế?
- **Trả lời trung thực & ghi điểm:**
  - **Lý do trong phạm vi đồ án:** Tắt RLS (`DISABLE ROW LEVEL SECURITY`) và query trực tiếp bảng `public.users` qua PostgREST giúp minh họa rõ luồng `POST /rest/v1/users` (Đăng ký) và `GET /rest/v1/users?username=eq...` (Đăng nhập) trên Node-RED mà không làm phức tạp thêm token refresh, đồng thời giữ cấu trúc bảng đồng nhất để dự phòng chéo với SQLite cục bộ.
  - **Rủi ro nếu triển khai thật & cách khắc phục:**
    1. *Lộ dữ liệu nếu để `anon`/`publishable` key + tắt RLS:* Trong thực tế phải **bật RLS** (`ENABLE ROW LEVEL SECURITY`) và viết Policy chỉ cho phép đọc/sửa dòng dữ liệu của chính user đó, hoặc dùng **Supabase Auth** (`/auth/v1/signup`, `/auth/v1/token`) để phát hành JWT session thay vì tự quản lý bảng `users` thô.
    2. *Mật khẩu plain text:* Thực tế bắt buộc băm mật khẩu bằng **bcrypt / argon2** (kèm salt) hoặc để Supabase Auth tự quản lý hash mật khẩu, không bao giờ truyền/lưu mật khẩu gốc.
    3. *Bảo vệ bí mật cấu hình:* Dự án đã tách toàn bộ key thật sang file `.env` (nằm trong `.gitignore`) và chỉ đưa mẫu cấu trúc vào [.env.example](file:///D:/HCMUS/IOT/pro/.env.example) để không lộ key khi đẩy code lên GitHub.

### Câu 15: Cơ chế kiểm tra quy tắc mật khẩu khi Đăng ký hiện tại thực hiện ở đâu? Nếu người dùng gửi HTTP request trực tiếp vào Supabase mà bỏ qua giao diện Web thì sao?
- **Trả lời chuẩn:**
  - Hiện tại 6 quy tắc mật khẩu (tối thiểu 8 ký tự, chữ hoa, chữ thường, số, ký tự đặc biệt, khớp mật khẩu nhập lại) được kiểm tra **phản hồi tức thì ở Frontend (AngularJS trong `ui_template`)**.
  - Nếu muốn chặn triệt để cả khi gọi API trực tiếp, có thể bổ sung thêm kiểm tra ở tầng Backend Node-RED (`fn_supa_reg_mf`) hoặc đặt ràng buộc **`CHECK`** trực tiếp trong PostgreSQL trên bảng `public.users` (ví dụ `CHECK (char_length(password) >= 8)`).

### Câu 16: Việc Node-RED Dashboard ẩn khối điều khiển trước khi đăng nhập có thật sự an toàn không nếu biết API hoặc WebSocket của Node-RED?
- **Trả lời chuẩn:**
  - UI chuyển đổi màn hình qua biến trạng thái `view` (`login` / `register` / `dashboard`), nhưng quan trọng hơn là **tất cả các hàm điều khiển ở Server Node-RED** (`fn_servo_open_mf`, `fn_led_ctrl_mf`) đều kiểm tra `if (!flow.get('logged_user'))` trước khi cho phép gửi lệnh MQTT. Tuy nhiên, nếu dùng cho nhiều người dùng đồng thời trên nhiều trình duyệt khác nhau, `flow.get('logged_user')` đang là trạng thái dùng chung theo flow (`socketid` chưa tách phiên); hướng nâng cấp là lưu phiên đăng nhập theo `msg._socketId` hoặc dùng token JWT cho từng client kết nối.

---

## PHẦN 6: TÌNH HUỐNG SỰ CỐ & TÍCH HỢP NHÓM (TUẦN 11)

### Câu 17: Nếu khi Barie đang mở (`90°`), bất ngờ mất WiFi hoặc Node-RED bị tắt trước khi xe đi qua, thanh chắn có tự đóng lại được không?
- **Trả lời chuẩn:**
  - Với kiến trúc hiện tại (logic `1 -> 0` đặt trên Node-RED để tách bạch phần việc của Minh và Đạt trong giai đoạn chưa ghép mạch), nếu Node-RED sập ngay lúc cổng đang mở thì lệnh `{"servo": 0}` sẽ không được gửi xuống.
  - **Hướng xử lý khi ghép hoàn chỉnh (Tuần 11):**
    1. Bổ sung **Timer an toàn (Failsafe timeout)** ngay trên ESP8266 (ví dụ mở quá `15 – 30 giây` mà không nhận lệnh mới và cảm biến IR không phát hiện vật cản thì tự hạ về `0°`).
    2. Đồng thời có thể đọc trực tiếp tín hiệu sườn xuống IR hoặc nút nhấn cục bộ trên ESP8266 để trạm vẫn tự đóng cổng được ngay cả khi mất Internet/Node-RED.

### Câu 18: Khi ghép với phần việc của bạn Phan Văn Bá Đạt ở Tuần 11 (`ID 1`, `ID 3`, `ID 4`, `ID 7`, `ID 8`), hai bạn đồng bộ với nhau dựa trên quy ước nào để không xung đột?
- **Trả lời chuẩn:**
  - Thống nhất qua bản hợp đồng [mqtt_api_contract.json](file:///D:/HCMUS/IOT/pro/docs/mqtt_api_contract.json):
    - **Chân GPIO không trùng nhau:** Minh dùng `D7` (Servo), `D3`, `D8` (LED RGB); phần của Đạt dùng `D1/D2` (I2C cho BH1750 & LCD 1602), `D5` (IR) và chân nút nhấn riêng.
    - **Topics MQTT cố định:** Đạt publish `tram/sensor/ir` (`{"ir": 1/0}`) và `tram/sensor/lux` (`{"lux": ...}`); Node-RED của Minh đã subscribe sẵn 2 topic này để tự động đóng Barie, cập nhật thẻ Dashboard và đồng bộ lên ThingSpeak — nên khi ghép code lại sẽ chạy khớp ngay mà không cần sửa cấu trúc JSON.

---

## MẸO TRẢ LỜI NHANH KHI BẢO VỆ TRƯỚC HỘI ĐỒNG
1. **Giữ đúng trọng tâm phần mình làm (`ID 2`, `ID 5`, `ID 6`, `ID 9`):** Nói rõ phần nào mình trực tiếp thiết kế (UI Node-RED, MQTT control Servo/LED, ThingSpeak rate limit 15s, Supabase + SQLite failover, Firmware Servo + LED RGB) và phần nào chuẩn bị sẵn interface để ghép với Đạt (`tram/sensor/ir`, `tram/sensor/lux`, khung Gmail SMTP).
2. **Thẳng thắn về hạn chế và có sẵn phương án nâng cấp:** Giảng viên rất thích sinh viên biết rõ giới hạn đồ án (ví dụ: tắt RLS, mật khẩu chưa hash, port 1883 chưa TLS, chân `GPIO0/15` cần chú ý mức logic lúc boot, cần nguồn 5V đủ dòng cho Servo) và nêu được cách xử lý đúng kỹ thuật như các câu 5, 14, 17 ở trên.
