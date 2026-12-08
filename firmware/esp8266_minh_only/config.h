#ifndef CONFIG_H
#define CONFIG_H

// ==================== CẤU HÌNH WIFI ====================
const char* WIFI_SSID     = "TEN_WIFI_CUA_BAN";
const char* WIFI_PASSWORD = "MAT_KHAU_WIFI";

// ==================== CẤU HÌNH MQTT ====================
const char* MQTT_SERVER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;

// ==================== TOPICS MQTT ====================
const char* TOPIC_CTRL_SERVO = "tram/ctrl/servo";  // ID 2 (YCCB 2)
const char* TOPIC_CTRL_LED   = "tram/ctrl/led";    // ID 5 (YCNC 3)

// ==================== CHÂN PHẦN CỨNG ESP8266 ====================
#define SERVO_PIN  D7   // GPIO13 - Xuất xung PWM điều khiển Servo SG90
#define LED_R_PIN  D3   // GPIO0  - Kênh Đỏ (Đầy bãi / Dừng)
#define LED_G_PIN  D8   // GPIO15 - Kênh Xanh lá (Trống bãi / Cho qua)

// Góc mở & đóng thanh chắn Barie
#define BARIE_OPEN_ANGLE   90
#define BARIE_CLOSE_ANGLE  0

#endif
