#pragma once
#include <Arduino.h>

// =====================================================================
// GIAO THỨC ESP-NOW V1  (Node Sensor <-> Node Center)
// Phần struct bên dưới PHẢI giống hệt firmware/node_center/include/espnow.h
// (cùng thứ tự field, packed). Center chỉ nhận gói có đúng
// len == sizeof(struct_telemetry) nên sai 1 byte là mất toàn bộ dữ liệu.
// =====================================================================

// 3 mức tưới. Gateway/CoreIOT hiện chỉ dùng 0 (tắt) và 2 (bật);
// mức 1 chỉ xuất hiện khi RPC setPumpLevel gửi trực tiếp tới Center.
enum PumpLevel : uint8_t
{
    PUMP_OFF_GREEN = 0,  // Tắt
    PUMP_LOW_YELLOW = 1, // Bơm ít
    PUMP_HIGH_RED = 2    // Bơm nhiều
};

// Node Sensor -> Center (Center đóng gói thành JSON gửi gateway/CoreIOT)
typedef struct __attribute__((packed))
{
    uint32_t packet_id;   // Số thứ tự gói (1, 2, 3...)
    float temp;           // Nhiệt độ không khí (°C)
    float hum_air;        // Độ ẩm không khí (%)
    int hum_soil;         // Độ ẩm đất (%)
    int light;            // Cường độ ánh sáng (%)
    int nitrogen;         // N (mg/kg)
    int phosphorus;       // P (mg/kg)
    int potassium;        // K (mg/kg)
    PumpLevel pump_level; // Trạng thái bơm THỰC TẾ: 0 tắt, 1/2 đang bơm
    bool fan_state;       // Trạng thái quạt THỰC TẾ
    bool auto_mode;       // Trạng thái chế độ THỰC TẾ: true = AUTO, false = MANUAL
} struct_telemetry;

// Center -> Node Sensor (từ Web gateway / CoreIOT RPC / Web LAN của Center)
typedef struct __attribute__((packed))
{
    PumpLevel target_level; // Mức bơm yêu cầu (chỉ áp dụng ở MANUAL)
    bool set_fan;           // Quạt yêu cầu (chỉ áp dụng ở MANUAL)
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

static_assert(sizeof(struct_telemetry) == 35, "struct_telemetry phai khop Node Center (34 byte)");
static_assert(sizeof(struct_command) == 9, "struct_command phai khop Node Center (9 byte)");

// Đồng bộ kênh Wi-Fi với router mà Node Center đang kết nối rồi khởi tạo ESP-NOW
bool espnow_sensor_init(const uint8_t *center_mac, const char *router_ssid);
bool espnow_send_telemetry(const struct_telemetry &pkt);

uint32_t espnow_get_sent_count();
uint32_t espnow_get_success_count();
uint32_t espnow_get_fail_count();
uint32_t espnow_get_rx_dropped();
