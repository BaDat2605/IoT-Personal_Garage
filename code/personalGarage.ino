#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <BH1750.h>
#include <time.h>
#include <ArduinoJson.h>
#include "personalGarage_secrets.h"

// ================== 1. CẤU HÌNH WIFI & MQTT ==================
const char* ssid        = WIFI_SSID;
const char* password    = WIFI_PASSWORD;
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;

// Các Topic MQTT
const char* TOPIC_BARRIER_CMD = "tram/ctrl/servo";
const char* TOPIC_LED_CMD     = "tram/ctrl/led";
const char* TOPIC_IR_STATUS   = "tram/sensor/ir";
const char* TOPIC_LUX_STATUS  = "tram/sensor/lux";
const char* TOPIC_BARRIER_STATUS = "24C07_23_PrivateParkingLot/barrier/status";
const char* TOPIC_LED_STATUS     = "24C07_23_PrivateParkingLot/led/status";
const char* TOPIC_SUN_LEVEL      = "24C07_23_PrivateParkingLot/lux/level";
const char* TOPIC_ALERT          = "24C07_23_PrivateParkingLot/alert";

// ================== 2. CẤU HÌNH CHÂN PHẦN CỨNG ==================
#define PIN_IR      D3 // GPIO0  - Cảm biến IR (Trống = 0, Có vật cản = 1)
#define PIN_SERVO   D4 // GPIO2  - Động cơ Servo SG90
#define PIN_LED_R   D5 // GPIO14 - LED Red
#define PIN_LED_G   D6 // GPIO12 - LED Green
#define PIN_LED_B   D7 // GPIO13 - LED Blue
#define PIN_BTN     D8 // GPIO15 - Nút nhấn (Thả = 0, Nhấn = 1)

// ================== 3. THÔNG SỐ SERVO & LED ==================
const int SERVO_CLOSE_ANGLE = 0;   // Vị trí CLOSE = 0 độ (Bình thường)
const int SERVO_OPEN_ANGLE  = 90;  // Vị trí OPEN  = 90 độ (Kích hoạt)
const bool LED_COMMON_ANODE = false;

// ================== 4. KHỞI TẠO ĐỐI TƯỢNG ==================
WiFiClient espClient;
PubSubClient client(espClient);
Servo barrierServo;
LiquidCrystal_I2C lcd(0x27, 16, 2); // Đổi thành 0x3F nếu LCD không lên chữ
BH1750 lightMeter;

// ================== 5. BIẾN TRẠNG THÁI & THỜI GIAN ==================
int currentAngle = SERVO_CLOSE_ANGLE;
bool isLedRed = false;             // false = Xanh (FREE), true = Đỏ (PARK)
unsigned long lastMqttAttempt = 0;

// Chế độ LCD: 0 = Thời gian NTP | 1 = BH1750 & Mức nắng | 2 = Chủ nhà PVBDAT
int lcdMode = 0;
int lastBtnState = 0;
int stableBtnState = 0;
unsigned long lastDebounceTime = 0;
unsigned long lastLcdUpdate = 0;

// Quản lý chu trình IR (0 -> 1 -> 0), trễ 1s đóng barie và cảnh báo kẹt 5s
int lastIrState = 0;
bool irVehicleEntered = false;     // Đánh dấu đã ghi nhận bước 0 -> 1 khi barie mở
unsigned long irDetectStartTime = 0;
bool stuckAlertSent = false;

bool pendingClose = false;         // Cờ chờ đóng barie sau 1 giây
unsigned long closeTriggerTime = 0;
const unsigned long CLOSE_DELAY_MS = 1000; // Trễ 1 giây (1000ms) trước khi đóng

// Cảm biến ánh sáng BH1750
float currentLux = 0.0;
unsigned long lastLuxPublish = 0;
const unsigned long LUX_PUBLISH_INTERVAL = 2000;

// ================== HÀM PHÂN LOẠI MỨC ĐỘ NẮNG ==================
String getSunLevel(float lux) {
  if (lux < 0)     return "LOI CAM BIEN";
  if (lux < 30)    return "TOI / BAN DEM";
  if (lux < 300)   return "RAM MAT";
  if (lux < 2000)  return "SANG VUA";
  if (lux < 10000) return "NANG NHE";
  return "NANG GAT";
}

// ================== HÀM ĐIỀU KHIỂN LED RGB ==================
void setRGB(bool r, bool g, bool b) {
  if (LED_COMMON_ANODE) {
    digitalWrite(PIN_LED_R, r ? LOW : HIGH);
    digitalWrite(PIN_LED_G, g ? LOW : HIGH);
    digitalWrite(PIN_LED_B, b ? LOW : HIGH);
  } else {
    digitalWrite(PIN_LED_R, r ? HIGH : LOW);
    digitalWrite(PIN_LED_G, g ? HIGH : LOW);
    digitalWrite(PIN_LED_B, b ? HIGH : LOW);
  }
}

void publishIrStatus(int irState) {
  StaticJsonDocument<32> doc;
  doc["ir"] = irState;
  String payload;
  serializeJson(doc, payload);
  client.publish(TOPIC_IR_STATUS, payload.c_str());
}

void publishLuxStatus(float lux) {
  StaticJsonDocument<48> doc;
  doc["lux"] = lux;
  String payload;
  serializeJson(doc, payload);
  client.publish(TOPIC_LUX_STATUS, payload.c_str());
}

// ================== HÀM QUAY SERVO MƯỢT TỚI GÓC CHỈ ĐỊNH ==================
void setBarrierAngle(int targetAngle) {
  if (targetAngle == currentAngle) return;

  Serial.print("[SERVO] Quay tu ");
  Serial.print(currentAngle);
  Serial.print(" -> ");
  Serial.print(targetAngle);
  Serial.println(" do...");

  if (targetAngle > currentAngle) {
    for (int pos = currentAngle; pos <= targetAngle; pos += 3) {
      barrierServo.write(pos);
      delay(15);
    }
  } else {
    for (int pos = currentAngle; pos >= targetAngle; pos -= 3) {
      barrierServo.write(pos);
      delay(15);
    }
  }
  barrierServo.write(targetAngle);
  currentAngle = targetAngle;

  // Reset toàn bộ cờ theo dõi IR khi barie đổi trạng thái đóng/mở
  irVehicleEntered = false;
  stuckAlertSent = false;
  pendingClose = false;
  lastIrState = !digitalRead(PIN_IR);
  if (lastIrState == 1) {
    irDetectStartTime = millis();
  }
}

// ================== HÀM CẬP NHẬT HIỂN THỊ LCD (3 CHẾ ĐỘ) ==================
void updateDisplay(float lux) {
  lcd.clear();

  if (lcdMode == 0) {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);

    if (timeinfo->tm_year + 1900 > 2020) {
      char dateBuf[17];
      char timeBuf[17];
      sprintf(dateBuf, "NGAY: %02d/%02d/%04d", timeinfo->tm_mday, timeinfo->tm_mon + 1, timeinfo->tm_year + 1900);
      sprintf(timeBuf, "GIO :   %02d:%02d:%02d", timeinfo->tm_hour, timeinfo->tm_min, timeinfo->tm_sec);
      
      lcd.setCursor(0, 0);
      lcd.print(dateBuf);
      lcd.setCursor(0, 1);
      lcd.print(timeBuf);
    } else {
      unsigned long sec = millis() / 1000;
      char upBuf[17];
      sprintf(upBuf, "Uptime: %02lu:%02lu:%02lu", sec / 3600, (sec % 3600) / 60, sec % 60);
      lcd.setCursor(0, 0);
      lcd.print("DANG DONG BO GIO");
      lcd.setCursor(0, 1);
      lcd.print(upBuf);
    }
  } 
  else if (lcdMode == 1) {
    lcd.setCursor(0, 0);
    if (lux >= 0) {
      lcd.print("LUX: ");
      lcd.print(lux, 1);
      lcd.print(" lx");
    } else {
      lcd.print("Loi cam bien!");
    }
    lcd.setCursor(0, 1);
    lcd.print(getSunLevel(lux));
  } 
  else if (lcdMode == 2) {
    lcd.setCursor(0, 0);
    lcd.print("24127023-PVBDAT");
    lcd.setCursor(0, 1);
    lcd.print("24127077-DNMINH");
  }
}

// ================== NHẬN LỆNH TỪ MQTT ==================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, payload, length);
  if (error) {
    Serial.print("[MQTT] JSON khong hop le: ");
    Serial.println(error.c_str());
    return;
  }

  Serial.print("[MQTT IN] ");
  Serial.print(topic);
  Serial.print(" -> ");
  serializeJson(doc, Serial);
  Serial.println();

  String topicName(topic);

  if (topicName == TOPIC_BARRIER_CMD) {
    if (!doc["servo"].is<int>()) {
      Serial.println("[MQTT] Thieu truong servo hop le.");
      return;
    }

    int angle = doc["servo"];
    if (angle == SERVO_OPEN_ANGLE) {
      if (isLedRed) {
        Serial.println("[BARRIER] TU CHOI MO! Den dang DO (PARK).");
        client.publish(TOPIC_ALERT, "BLOCKED_LED_RED");
        client.publish(TOPIC_BARRIER_STATUS, "0");
      } else {
        setBarrierAngle(SERVO_OPEN_ANGLE);
        client.publish(TOPIC_BARRIER_STATUS, "1");
        Serial.println("[BARRIER] OPEN -> 90 do");
      }
    } else if (angle == SERVO_CLOSE_ANGLE) {
      setBarrierAngle(SERVO_CLOSE_ANGLE);
      client.publish(TOPIC_BARRIER_STATUS, "0");
      Serial.println("[BARRIER] CLOSE -> 0 do");
    } else {
      Serial.println("[MQTT] Goc servo chi ho tro 0 hoac 90.");
    }
  } else if (topicName == TOPIC_LED_CMD) {
    String color = doc["led"] | "";
    color.toUpperCase();
    if (color == "RED") {
      isLedRed = true;
      setRGB(true, false, false);
      client.publish(TOPIC_LED_STATUS, "1");
      Serial.println("[LED] PARK -> DO");
    } else if (color == "GREEN") {
      isLedRed = false;
      setRGB(false, true, false);
      client.publish(TOPIC_LED_STATUS, "0");
      Serial.println("[LED] FREE -> XANH LA");
    } else {
      Serial.println("[MQTT] Mau LED chi ho tro RED hoac GREEN.");
    }
  }
}

// ================== KẾT NỐI WIFI & ĐỒNG BỘ GIỜ NTP ==================
void setupWiFi() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  Serial.print("[WIFI] Dang ket noi toi ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int col = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    lcd.setCursor(col % 16, 1);
    lcd.print(".");
    col++;
  }
  Serial.println("\n[WIFI] Ket noi thanh cong! IP: " + WiFi.localIP().toString());
  
  configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connected!");
  lcd.setCursor(0, 1);
  lcd.print(WiFi.localIP());
  delay(1000);
}

// ================== KẾT NỐI LẠI MQTT ==================
void reconnectMQTT() {
  if (!client.connected()) {
    unsigned long now = millis();
    if (now - lastMqttAttempt > 5000) {
      lastMqttAttempt = now;
      Serial.print("[MQTT] Dang ket noi Broker...");
      String clientId = "ESP8266_24C07_23_" + String(random(0xffff), HEX);
      if (client.connect(clientId.c_str())) {
        Serial.println(" THANH CONG!");
        client.subscribe(TOPIC_BARRIER_CMD);
        client.subscribe(TOPIC_LED_CMD);

        client.publish(TOPIC_BARRIER_STATUS, currentAngle == SERVO_OPEN_ANGLE ? "1" : "0");
        client.publish(TOPIC_LED_STATUS, isLedRed ? "1" : "0");
        publishIrStatus(0);
      } else {
        Serial.print(" THAT BAI (rc=");
        Serial.print(client.state());
        Serial.println("). Thu lai sau 5s...");
      }
    }
  }
}

// ================== SETUP ==================
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_IR, INPUT);
  pinMode(PIN_BTN, INPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);

  isLedRed = false;
  setRGB(false, true, false); // Mặc định 0: Xanh lá (FREE)
  barrierServo.attach(PIN_SERVO, 500, 2400);
  barrierServo.write(SERVO_CLOSE_ANGLE);
  delay(300);

  Wire.begin(D2, D1);
  lcd.init();
  lcd.backlight();

  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    Serial.println("[BH1750] OK!");
  } else {
    Serial.println("[BH1750] Loi ket noi!");
  }

  setupWiFi();

  currentLux = lightMeter.readLightLevel();
  updateDisplay(currentLux);

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(mqttCallback);

  Serial.println("[SYSTEM] San sang!");
}

// ================== LOOP ==================
void loop() {
  unsigned long now = millis();

  // 1. Duy trì kết nối MQTT
  if (!client.connected()) {
    reconnectMQTT();
  } else {
    client.loop();
  }

  // 2. Xử lý nút nhấn D8 (0 = thả, 1 = nhấn) với chống dội 50ms
  int reading = digitalRead(PIN_BTN);
  if (reading != lastBtnState) {
    lastDebounceTime = now;
  }

  if ((now - lastDebounceTime) > 50) {
    if (reading != stableBtnState) {
      stableBtnState = reading;
      if (stableBtnState == 1) {
        lcdMode = (lcdMode + 1) % 3;
        currentLux = lightMeter.readLightLevel();
        updateDisplay(currentLux);
      }
    }
  }
  lastBtnState = reading;

  // 3. CHỈ XỬ LÝ IR KHI SERVO ĐANG MỞ (90 độ)
  if (currentAngle == SERVO_OPEN_ANGLE) {
    int irState = !digitalRead(PIN_IR); // Có vật cản = 1, Trống = 0

    if (irState != lastIrState) {
      Serial.print("[IR ACTIVE] Trang thai doi thanh: ");
      Serial.println(irState);

      if (client.connected()) {
        publishIrStatus(irState);
      }

      // Bước 0 -> 1: Phát hiện vật thể đi vào vùng cảm biến
      if (lastIrState == 0 && irState == 1) {
        irVehicleEntered = true;
        irDetectStartTime = now;
        stuckAlertSent = false;
        pendingClose = false; // Hủy lệnh chờ đóng nếu có vật thể khác đi vào
      }
      // Bước 1 -> 0: Vật thể đã đi qua (0 -> 1 -> 0) -> Bắt đầu đếm trễ 1s trước khi đóng
      else if (lastIrState == 1 && irState == 0 && irVehicleEntered) {
        Serial.println("[BARRIER] Xe da qua (0 -> 1 -> 0) -> Cho 1s de dong...");
        pendingClose = true;
        closeTriggerTime = now;
      }

      lastIrState = irState;
      delay(50);
    }

    // Thực hiện đóng barie sau khi đã đủ thời gian trễ 1 giây (1000ms)
    if (pendingClose && (now - closeTriggerTime >= CLOSE_DELAY_MS)) {
      pendingClose = false;
      Serial.println("[BARRIER] Da du 1s -> Dong barie!");
      setBarrierAngle(SERVO_CLOSE_ANGLE);
      if (client.connected()) {
        client.publish(TOPIC_BARRIER_STATUS, "0");
      }
    }

    // Kiểm tra kẹt vật cản quá 5 giây (irState giữ mức 1 liên tục > 5000ms)
    if (irState == 1 && !stuckAlertSent && (now - irDetectStartTime >= 5000)) {
      stuckAlertSent = true;
      Serial.println("[ALERT] Vat can bi ket qua 5s!");
      if (client.connected()) {
        client.publish(TOPIC_ALERT, "OBSTACLE_STUCK_5S");
      }
    }
  }

  // 4. Cập nhật LCD mỗi 1 giây khi ở Mode 0 hoặc Mode 1
  if ((lcdMode == 0 || lcdMode == 1) && (now - lastLcdUpdate >= 1000)) {
    lastLcdUpdate = now;
    if (lcdMode == 1) {
      currentLux = lightMeter.readLightLevel();
    }
    updateDisplay(currentLux);
  }

  // 5. Gửi trị số Lux và Mức độ nắng lên MQTT mỗi 2 giây
  if (now - lastLuxPublish >= LUX_PUBLISH_INTERVAL) {
    lastLuxPublish = now;
    currentLux = lightMeter.readLightLevel();

    if (currentLux >= 0 && client.connected()) {
      publishLuxStatus(currentLux);
      client.publish(TOPIC_SUN_LEVEL, getSunLevel(currentLux).c_str());
    }
  }
}