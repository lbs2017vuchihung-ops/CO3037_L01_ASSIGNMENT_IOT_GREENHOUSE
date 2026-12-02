#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include <Arduino.h>
#include "espnow.h"

// Khởi tạo màn hình OLED 0.96" SSD1306 qua I2C với chân SDA/SCL cấu hình trong config.h
bool oled_init(int sda_pin, int scl_pin);

// Hiển thị màn hình khởi động kèm địa chỉ MAC của Node Center
void oled_show_boot(const String &mac_addr);

// Cập nhật dữ liệu cảm biến & trạng thái thiết bị lên OLED (tự xoay 3 trang)
void oled_update_telemetry(const struct_telemetry &data, uint32_t rx_count, bool wifi_ok, bool iot_ok);

#endif