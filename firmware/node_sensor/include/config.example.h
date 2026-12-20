#pragma once
#include <Arduino.h>

// =========================================================================
// 1. CẤU HÌNH MẠNG & ESP-NOW (T06)
// =========================================================================
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// Địa chỉ MAC thật của mạch Node Center (đối chiếu dòng "Dia chi MAC YoloUNO Center" trên Serial)
const uint8_t CENTER_MAC_ADDR[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// =========================================================================
// 2. XY-K485 & CẢM BIẾN NPK ĐẤT (UART1)
// =========================================================================
#define NPK_TX_PIN 43
#define NPK_RX_PIN 44
#define NPK_BAUD_RATE 9600
#define NPK_SLAVE_ID 1
#define NPK_REG_START 0x001E
#define NPK_REG_COUNT 3

// =========================================================================
// 3. BUS I2C CHUNG (DHT20 + BH1750FVI)
// =========================================================================
#define I2C_SDA_PIN 11
#define I2C_SCL_PIN 12
#define BH1750_I2C_ADDR 0x23
#define LIGHT_MAX_LUX 65535

// =========================================================================
// 4. CẢM BIẾN ĐỘ ẨM ĐẤT CAPACITIVE V1.2 (ANALOG)
// =========================================================================
#define SOIL_MOISTURE_PIN 1 // Cổng A0 trên Yolo UNO
#define SOIL_DRY_VALUE 3200 // Giá trị ADC khi khô
#define SOIL_WET_VALUE 1400 // Giá trị ADC khi ướt

// =========================================================================
// 5. RELAY 2 KÊNH (BƠM & QUẠT) + ĐÈN GIAO THÔNG OHSTEM
// =========================================================================
#define RELAY_PUMP_PIN 8 // D5 - Kênh 1 điều khiển máy bơm
#define RELAY_FAN_PIN 9  // D6 - Kênh 2 điều khiển quạt
#define FAN_RELAY_PIN RELAY_FAN_PIN
#define RELAY_ACTIVE_LEVEL HIGH // Đổi thành HIGH nếu module relay kích mức cao

// Chân 2-bit điều khiển module đèn giao thông OhStem (cổng Grove A3-A2)
#define TRAFFIC_PIN_A 4 // A3 trên Yolo UNO
#define TRAFFIC_PIN_B 3 // A2 trên Yolo UNO

// Ngưỡng nhiệt độ hiển thị 3 mức Đèn giao thông (°C)
#define TEMP_LIGHT_YELLOW 30.0f // Từ 30°C đến 35°C -> Đèn Vàng
#define TEMP_LIGHT_RED 35.0f    // Trên 35°C         -> Đèn Đỏ

// =========================================================================
// 6. CHU KỲ ĐỌC CẢM BIẾN, TELEMETRY & NGƯỠNG TỰ ĐỘNG MẶC ĐỊNH
// =========================================================================
#define SAMPLE_DHT_MS 2000U     // Đọc DHT20 mỗi 2 giây
#define SAMPLE_SOIL_MS 1000U    // Đọc độ ẩm đất mỗi 1 giây
#define SAMPLE_LIGHT_MS 1000U   // Đọc ánh sáng BH1750 mỗi 1 giây
#define SAMPLE_NPK_MS 5000U     // Đọc NPK RS485 mỗi 5 giây
#define CONTROL_STALE_MS 15000U // Quá 15 giây không có mẫu mới -> coi là dữ liệu cũ
#define TELEMETRY_MS 2000U      // Gửi gói ESP-NOW lên Node Center mỗi 2 giây
#define SENSOR_DEBUG_LOG 1      // Bật in log debug ra Serial Monitor

#define TEMP_THRESHOLD_HIGH 35.0f  // Ngưỡng nhiệt độ mặc định (°C)
#define SOIL_THRESHOLD_DEFAULT 40  // Ngưỡng độ ẩm đất mặc định (%) - khớp Gateway/CoreIOT
#define SOIL_PUMP_ON_THRESHOLD 40  // Dưới 40% -> MỞ bơm
#define SOIL_PUMP_OFF_THRESHOLD 45 // Từ 45% trở lên -> TẮT bơm