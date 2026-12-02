#include "actuator.h"
#include "config.h"
#include "dht20_sensor.h"

static bool is_auto_mode = true;
static PumpLevel current_level = PUMP_OFF_GREEN;

static void set_traffic_light(bool bit_a, bool bit_b) {
  digitalWrite(TRAFFIC_PIN_A, bit_a ? HIGH : LOW);
  digitalWrite(TRAFFIC_PIN_B, bit_b ? HIGH : LOW);
}

static void set_outputs(PumpLevel level) {
  current_level = level;
  bool pump_on = (level == PUMP_LOW_YELLOW || level == PUMP_HIGH_RED);
  digitalWrite(RELAY_PUMP_PIN, pump_on ? RELAY_ACTIVE_LEVEL : !RELAY_ACTIVE_LEVEL);

  // Xuất mã 2-bit (A, B) cho module đèn giao thông OhStem (cổng Grove A3-A2):
  // 00: OFF | 01: Vàng | 10: Xanh | 11: Đỏ
  switch (level) {
    case PUMP_OFF_GREEN:
      set_traffic_light(1, 0); // 10 -> Đèn Xanh (Tắt bơm)
      break;
    case PUMP_LOW_YELLOW:
      set_traffic_light(0, 1); // 01 -> Đèn Vàng (Bơm ít)
      break;
    case PUMP_HIGH_RED:
      set_traffic_light(1, 1); // 11 -> Đèn Đỏ (Bơm nhiều)
      break;
    default:
      set_traffic_light(0, 0); // 00 -> Tắt đèn
      break;
  }
}

void actuator_init() {
  pinMode(RELAY_PUMP_PIN, OUTPUT);
  pinMode(RELAY_FAN_PIN, OUTPUT);
  pinMode(TRAFFIC_PIN_A, OUTPUT);
  pinMode(TRAFFIC_PIN_B, OUTPUT);

  set_traffic_light(0, 0);
  set_outputs(PUMP_OFF_GREEN);
  digitalWrite(RELAY_FAN_PIN, !RELAY_ACTIVE_LEVEL);
}

void actuator_set_auto_mode(bool auto_mode) {
  is_auto_mode = auto_mode;
}

void actuator_set_level(PumpLevel level) {
  set_outputs(level);
}

PumpLevel actuator_update(int soil_percent) {
  if (is_auto_mode) {
    // 1. Tự động điều khiển bơm + đèn giao thông theo độ ẩm đất
    if (soil_percent < 25) {
      set_outputs(PUMP_HIGH_RED);
    } else if (soil_percent < 45) {
      set_outputs(PUMP_LOW_YELLOW);
    } else {
      set_outputs(PUMP_OFF_GREEN);
    }

    // 2. Tự động bật quạt theo nhiệt độ không khí từ DHT20
    float temp = dht20_read_temp();
    if (temp > 30.0f) {
      digitalWrite(RELAY_FAN_PIN, RELAY_ACTIVE_LEVEL);
    } else if (temp > 0.0f && temp < 29.0f) {
      digitalWrite(RELAY_FAN_PIN, !RELAY_ACTIVE_LEVEL);
    }
  }
  return current_level;
}