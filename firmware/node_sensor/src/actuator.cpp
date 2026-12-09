#include "actuator.h"
#include "config.h"

static bool is_auto_mode = false;                     // Mặc định false để nhường quyền tự động cho CoreIOT RuleChain
static PumpLevel current_pump_state = PUMP_OFF_GREEN; // PUMP_OFF_GREEN = TẮT, PUMP_HIGH_RED = MỞ

static void set_traffic_light(bool bit_a, bool bit_b)
{
  digitalWrite(TRAFFIC_PIN_A, bit_a ? HIGH : LOW);
  digitalWrite(TRAFFIC_PIN_B, bit_b ? HIGH : LOW);
}

// Cập nhật 3 màu Đèn giao thông dựa trực tiếp vào nhiệt độ không khí (°C)
static void update_traffic_light_by_temp(float temp)
{
  if (isnan(temp) || temp <= 0.0f)
  {
    set_traffic_light(0, 0); // 00 -> Tắt đèn nếu cảm biến DHT20 chưa đọc được
    return;
  }

  if (temp > TEMP_LIGHT_RED)
  {
    set_traffic_light(1, 1); // 11 -> Đèn Đỏ (Quá nóng > 35°C)
  }
  else if (temp >= TEMP_LIGHT_YELLOW)
  {
    set_traffic_light(0, 1); // 01 -> Đèn Vàng (Ấm 30°C - 35°C)
  }
  else
  {
    set_traffic_light(1, 0); // 10 -> Đèn Xanh (Mát mẻ < 30°C)
  }
}

// Điều khiển Relay Máy bơm chỉ với 2 trạng thái: MỞ hoặc TẮT
void actuator_set_pump(bool turn_on)
{
  current_pump_state = turn_on ? PUMP_HIGH_RED : PUMP_OFF_GREEN;
  digitalWrite(RELAY_PUMP_PIN, turn_on ? RELAY_ACTIVE_LEVEL : !RELAY_ACTIVE_LEVEL);
}

void actuator_init()
{
  pinMode(RELAY_PUMP_PIN, OUTPUT);
  pinMode(TRAFFIC_PIN_A, OUTPUT);
  pinMode(TRAFFIC_PIN_B, OUTPUT);

  set_traffic_light(0, 0);
  actuator_set_pump(false); // Mặc định TẮT bơm khi khởi động
}

void actuator_set_auto_mode(bool auto_mode)
{
  is_auto_mode = auto_mode;
}

void actuator_set_level(PumpLevel level)
{
  // Bất kỳ mức nào khác 0 đều hiểu là MỞ bơm, mức 0 là TẮT bơm
  actuator_set_pump(level != PUMP_OFF_GREEN);
}

PumpLevel actuator_update(int soil_percent, float temp)
{
  // 1. Luôn cập nhật màu Đèn giao thông theo nhiệt độ hiện tại
  update_traffic_light_by_temp(temp);

  // 2. Tự động MỞ / TẮT máy bơm theo độ ẩm đất nếu đang ở chế độ tự động
  if (is_auto_mode)
  {
    if (soil_percent < SOIL_PUMP_ON_THRESHOLD)
    {
      actuator_set_pump(true); // MỞ bơm
    }
    else if (soil_percent >= SOIL_PUMP_OFF_THRESHOLD)
    {
      actuator_set_pump(false); // TẮT bơm
    }
  }

  return current_pump_state;
}