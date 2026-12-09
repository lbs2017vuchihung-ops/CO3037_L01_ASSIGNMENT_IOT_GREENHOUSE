#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// 1. Cấu hình Wi-Fi (Dùng chung kênh cho ESP-NOW, Webserver LAN và CoreIOT)
#define WIFI_SSID "ACLAB"
#define WIFI_PASS "ACLAB2023"

// 2. Địa chỉ MAC mẫu của mạch YoloUNO Slave (Node Cảm biến)
const uint8_t SLAVE_MAC[6] = {0x10, 0x20, 0xBA, 0x06, 0x18, 0x64};

// 3. Chân I2C nối màn hình OLED 0.96 inch (SSD1306)
#define OLED_SDA_PIN 11
#define OLED_SCL_PIN 12

// 4. Cấu hình kết nối CoreIOT (MQTT)
#define ENABLE_DIRECT_COREIOT_MQTT false
#define COREIOT_SERVER "app.coreiot.io"
#define COREIOT_PORT 1883
#define COREIOT_ACCESS_TOKEN "eWbLyaZCTVW9sPLwrfgi

#endif