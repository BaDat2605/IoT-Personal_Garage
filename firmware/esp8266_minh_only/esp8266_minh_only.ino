/*
  TRẠM BARIE THÔNG MINH - NHÓM 23
  Phần cứng phụ trách bởi: Đặng Nhật Minh (MSSV: 24127077)
  - ID 2 (YCCB 2): Điều khiển Servo SG90 (Chân D7 / GPIO13)
  - ID 5 (YCNC 3): Điều khiển LED RGB 5050 (Chân D3 = Đỏ, D8 = Xanh lá)
*/

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Servo.h>
#include "config.h"

WiFiClient espClient;
PubSubClient client(espClient);
Servo barieServo;

unsigned long lastReconnectAttempt = 0;

void setLedColor(const String& color) {
  if (color == "RED") {
    digitalWrite(LED_R_PIN, HIGH);
    digitalWrite(LED_G_PIN, LOW);
    Serial.println("[LED RGB - ID 5] Chuyển ĐÈN ĐỎ (Bãi đầy 1/1 - Dừng)");
  } else if (color == "GREEN") {
    digitalWrite(LED_R_PIN, LOW);
    digitalWrite(LED_G_PIN, HIGH);
    Serial.println("[LED RGB - ID 5] Chuyển ĐÈN XANH (Bãi trống 0/1 - Cho qua)");
  } else if (color == "OFF") {
    digitalWrite(LED_R_PIN, LOW);
    digitalWrite(LED_G_PIN, LOW);
    Serial.println("[LED RGB - ID 5] Tắt đèn");
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("[MQTT] Nhận từ topic [");
  Serial.print(topic);
  Serial.print("]: ");

  String rawMsg;
  for (unsigned int i = 0; i < length; i++) {
    rawMsg += (char)payload[i];
  }
  Serial.println(rawMsg);

  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, rawMsg);
  if (error) {
    Serial.print("[LỖI] Không parse được JSON: ");
    Serial.println(error.c_str());
    return;
  }

  String t = String(topic);

  // ID 2 (YCCB 2): Điều khiển góc thanh chắn Barie (90° mở / 0° đóng)
  if (t == TOPIC_CTRL_SERVO && doc.containsKey("servo")) {
    int angle = doc["servo"];
    angle = constrain(angle, 0, 180);
    barieServo.write(angle);
    Serial.print("[SERVO - ID 2] Đã xoay thanh chắn tới góc: ");
    Serial.print(angle);
    Serial.println(" độ");
  }

  // ID 5 (YCNC 3): Điều khiển màu đèn LED RGB 5050
  if (t == TOPIC_CTRL_LED && doc.containsKey("led")) {
    String color = doc["led"].as<String>();
    color.toUpperCase();
    setLedColor(color);
  }
}

boolean reconnectMQTT() {
  String clientId = "ESP8266_Minh_N23_" + String(random(0xffff), HEX);
  Serial.print("[MQTT] Đang kết nối tới ");
  Serial.print(MQTT_SERVER);
  Serial.print(" ... ");

  if (client.connect(clientId.c_str())) {
    Serial.println("THÀNH CÔNG!");
    client.subscribe(TOPIC_CTRL_SERVO);
    client.subscribe(TOPIC_CTRL_LED);
    Serial.println("[MQTT] Đã subscribe: tram/ctrl/servo & tram/ctrl/led");
    return true;
  } else {
    Serial.print("THẤT BẠI, rc=");
    Serial.println(client.state());
    return false;
  }
}

void setupWiFi() {
  delay(10);
  Serial.println();
  Serial.print("[WiFi] Đang kết nối tới: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("[WiFi] Đã kết nối! IP: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n=== KHỞI ĐỘNG HỆ THỐNG TRẠM BARIE (PHẦN ĐẶNG NHẬT MINH) ===");

  pinMode(LED_R_PIN, OUTPUT);
  pinMode(LED_G_PIN, OUTPUT);

  // Khởi tạo trạng thái an toàn ban đầu: Barie ĐÓNG (0°), Đèn XANH (Trống)
  barieServo.attach(SERVO_PIN);
  barieServo.write(BARIE_CLOSE_ANGLE);
  setLedColor("GREEN");

  setupWiFi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(mqttCallback);
}

void loop() {
  if (!client.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > 3000) {
      lastReconnectAttempt = now;
      if (reconnectMQTT()) {
        lastReconnectAttempt = 0;
      }
    }
  } else {
    client.loop();
  }
}
