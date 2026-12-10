#ifndef NODE_CENTER_ESPNOW_H
#define NODE_CENTER_ESPNOW_H

#include <Arduino.h>

enum PumpLevel : uint8_t
{
    PUMP_OFF_GREEN = 0,  // Đèn Xanh: Không bơm
    PUMP_LOW_YELLOW = 1, // Đèn Vàng: Bơm ít
    PUMP_HIGH_RED = 2    // Đèn Đỏ:   Bơm nhiều nước
};

typedef struct __attribute__((packed))
{
    uint32_t packet_id;
    float temp;
    float hum_air;
    int hum_soil;
    int light;
    int nitrogen;
    int phosphorus;
    int potassium;
    PumpLevel pump_level;
    bool fan_state;
    bool auto_mode;
} struct_telemetry;

typedef struct __attribute__((packed))
{
    PumpLevel target_level;
    bool set_fan;
    bool auto_mode;         // Chỉ áp dụng khi CMD_APPLY_MODE được bật
    uint8_t apply_flags;    // Các trường có hiệu lực, tránh slider đổi chế độ
    float temp_threshold;   // Slider nhiệt độ (15..45 C)
    uint8_t soil_threshold; // Slider độ ẩm đất (10..90 %)
} struct_command;

enum : uint8_t
{
    CMD_APPLY_MODE = 1 << 0,
    CMD_APPLY_MANUAL = 1 << 1,
    CMD_APPLY_TEMP_THRESHOLD = 1 << 2,
    CMD_APPLY_SOIL_THRESHOLD = 1 << 3
};

static_assert(sizeof(struct_command) == 9, "ESP-NOW slider command must be 9 bytes");

bool espnow_center_init(const uint8_t *slave_mac);
bool espnow_send_command(PumpLevel level, bool set_fan, bool auto_mode = false);
// Slider packet: does not modify AUTO/MANUAL or relay state.
bool espnow_send_thresholds(bool has_temp, float temp, bool has_soil, uint8_t soil);
// Kiểm tra và lấy gói tin mới nhất nếu vừa nhận được từ Node Slave
bool espnow_consume_new_telemetry(struct_telemetry *out_data, uint32_t *out_rx_count);
struct_telemetry espnow_get_latest_telemetry();

#endif