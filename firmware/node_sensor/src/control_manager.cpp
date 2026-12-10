#include "control_manager.h"
#include "control_logic.h"
#include "actuator.h"
#include "fan_driver.h"
#include "espnow.h"
#include "config.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <math.h>

namespace {
enum EventType : uint8_t { EVENT_COMMAND = 1, EVENT_SENSOR = 2 };
enum ValidBits : uint8_t { VALID_TEMP = 1 << 0, VALID_SOIL = 1 << 1, VALID_LIGHT = 1 << 2, VALID_NPK = 1 << 3 };

struct Event {
  EventType type;
  struct_command command;
  SensorEvent reading;
};

QueueHandle_t event_queue = nullptr;
GreenhouseControlLogic logic;

uint32_t packet_id = 0;
uint32_t last_telemetry_at = 0;
bool telemetry_started = false;

// sample_valid: cảm biến nào đang có số đo hợp lệ (dùng cho điều khiển an toàn).
// Các biến giá trị bên dưới luôn giữ số đo hợp lệ gần nhất (hoặc 0 nếu chưa từng đọc được)
// vì Center đưa thẳng giá trị vào JSON: NaN/-1 sẽ làm hỏng JSON hoặc hiển thị sai trên Web/CoreIOT.
uint8_t sample_valid = 0;
uint8_t sample_seen = 0; // cảm biến nào đã báo cáo ít nhất 1 lần (kể cả báo lỗi)
uint32_t temp_at = 0, soil_at = 0;
float temp = 0.0f, humidity = 0.0f;
int soil = 0, light = 0, nitrogen = 0, phosphorus = 0, potassium = 0;

// Mức bơm gần nhất mà Center yêu cầu (1 = ít, 2 = nhiều) để báo ngược lại đúng mức đó.
PumpLevel manual_level = PUMP_HIGH_RED;

PumpLevel current_pump_level() {
  if (!logic.pump_on) return PUMP_OFF_GREEN;
  return logic.auto_mode ? PUMP_HIGH_RED : manual_level;
}

bool temp_ok(uint32_t now) {
  return (sample_valid & VALID_TEMP) && now - temp_at <= CONTROL_STALE_MS;
}
bool soil_ok(uint32_t now) {
  return (sample_valid & VALID_SOIL) && now - soil_at <= CONTROL_STALE_MS;
}

void publish_status(uint32_t now) {
  struct_telemetry pkt = {};
  pkt.packet_id = ++packet_id;
  pkt.temp = temp;
  pkt.hum_air = humidity;
  pkt.hum_soil = soil;
  pkt.light = light;
  pkt.nitrogen = nitrogen;
  pkt.phosphorus = phosphorus;
  pkt.potassium = potassium;
  pkt.pump_level = current_pump_level();
  pkt.fan_state = logic.fan_on;
  const bool queued = espnow_send_telemetry(pkt);
  telemetry_started = true;
  last_telemetry_at = now;
#if SENSOR_DEBUG_LOG
  Serial.printf("[TX #%lu %s] T:%.1f H:%.1f Soil:%d%% Light:%d%% NPK:%d/%d/%d | Pump:%d Fan:%d Mode:%s Valid:0x%02X Safety:0x%02X | ESP-NOW ok:%lu fail:%lu\n",
                (unsigned long)pkt.packet_id, queued ? "OK" : "ERR",
                pkt.temp, pkt.hum_air, pkt.hum_soil, pkt.light, pkt.nitrogen, pkt.phosphorus, pkt.potassium,
                (int)pkt.pump_level, pkt.fan_state ? 1 : 0, logic.auto_mode ? "AUTO" : "MANUAL",
                (unsigned)sample_valid, (unsigned)logic.safety_flags,
                (unsigned long)espnow_get_success_count(), (unsigned long)espnow_get_fail_count());
#endif
}

void apply_outputs() {
  actuator_set_pump(logic.pump_on);
  fan_set_state(logic.fan_on);
  actuator_set_light(logic.led);
}

void update_logic(uint32_t now) {
  logic.update(temp, temp_ok(now), soil, soil_ok(now), now);
  apply_outputs();
}

void handle_sensor(const SensorEvent &e) {
  sample_seen |= (uint8_t)(1U << ((uint8_t)e.type - 1U));
  switch (e.type) {
    case SENSOR_DHT:
      if (e.valid) {
        temp = e.temperature; humidity = e.humidity; temp_at = e.measured_at_ms;
        sample_valid |= VALID_TEMP;
      } else sample_valid &= ~VALID_TEMP;
      break;
    case SENSOR_SOIL:
      if (e.valid) {
        soil = e.soil; soil_at = e.measured_at_ms;
        sample_valid |= VALID_SOIL;
      } else sample_valid &= ~VALID_SOIL;
      break;
    case SENSOR_LIGHT:
      if (e.valid) { light = e.light; sample_valid |= VALID_LIGHT; }
      else sample_valid &= ~VALID_LIGHT;
      break;
    case SENSOR_NPK:
      if (e.valid) {
        nitrogen = e.nitrogen; phosphorus = e.phosphorus; potassium = e.potassium;
        sample_valid |= VALID_NPK;
      } else sample_valid &= ~VALID_NPK;
      break;
  }
}

// Lệnh từ Center (Web gateway / CoreIOT RPC / Web LAN). Không có ACK trong giao thức V1:
// kết quả thực tế được báo lại qua gói telemetry gửi ngay sau lệnh.
void handle_command(const struct_command &cmd, uint32_t now) {
  // Slider chỉ cập nhật ngưỡng, KHÔNG chuyển chế độ hay chạm relay thủ công.
  if (cmd.apply_flags & CMD_APPLY_TEMP_THRESHOLD) {
    logic.temp_threshold = cmd.temp_threshold;
    Serial.printf("[SLIDER] temp_threshold=%.1f C\n", logic.temp_threshold);
  }
  if (cmd.apply_flags & CMD_APPLY_SOIL_THRESHOLD) {
    logic.soil_threshold = cmd.soil_threshold;
    Serial.printf("[SLIDER] soil_threshold=%u %%\n", (unsigned)logic.soil_threshold);
  }
  if (cmd.apply_flags & CMD_APPLY_MODE) {
    const bool was_auto = logic.auto_mode;
    // Mode-only command giữ trạng thái bơm/quạt, không áp dụng lệnh manual.
    if (cmd.auto_mode != was_auto) {
      logic.apply_remote(cmd.auto_mode, logic.pump_on, logic.fan_on, soil_ok(now), now);
    }
  }
  if ((cmd.apply_flags & CMD_APPLY_MANUAL) && !logic.auto_mode) {
    if (cmd.target_level != PUMP_OFF_GREEN) manual_level = cmd.target_level;
    logic.manual_pump(cmd.target_level != PUMP_OFF_GREEN, soil_ok(now), now);
    logic.manual_fan(cmd.set_fan);
  }
}

void control_task(void *) {
  for (;;) {
    Event e = {};
    const bool received = xQueueReceive(event_queue, &e, pdMS_TO_TICKS(100)) == pdTRUE;
    const uint32_t now = millis();
    const bool old_pump = logic.pump_on, old_fan = logic.fan_on;
    const PumpLevel old_level = current_pump_level();
    const bool got_command = received && e.type == EVENT_COMMAND;

    if (received) {
      if (e.type == EVENT_SENSOR) handle_sensor(e.reading);
      else if (got_command) handle_command(e.command, now);
    }
    update_logic(now); // Checks timeout / stale data even with no inbound events.

    // Chờ cả 4 cảm biến báo cáo lần đầu (tối đa 6s) rồi mới gửi gói đầu tiên, để không đẩy
    // soil/light/NPK = 0 giả lên Web/CoreIOT (CoreIOT có thể tạo alarm "Low Soil Moisture" từ số 0 đó).
    const bool warmed_up = sample_seen == 0x0F || now >= 6000U;
    const bool periodic = !telemetry_started || now - last_telemetry_at >= TELEMETRY_MS;
    const bool changed = old_pump != logic.pump_on || old_fan != logic.fan_on ||
                         old_level != current_pump_level();
    if (warmed_up && (periodic || changed || got_command)) publish_status(now);
  }
}
} // namespace

bool control_manager_start() {
  event_queue = xQueueCreate(16, sizeof(Event));
  if (!event_queue) return false;
  logic.temp_threshold = TEMP_THRESHOLD_HIGH;
  logic.soil_threshold = SOIL_THRESHOLD_DEFAULT;
  logic.auto_mode = false; // MANUAL khi khởi động, giống Gateway (auto_mode mặc định false)
  return xTaskCreate(control_task, "GreenhouseControl", 7168, nullptr, 3, nullptr) == pdPASS;
}
bool control_enqueue_command(const struct_command &c) {
  if (!event_queue) return false;
  Event e = {};
  e.type = EVENT_COMMAND;
  e.command = c;
  return xQueueSend(event_queue, &e, 0) == pdTRUE;
}
bool control_enqueue_sensor(const SensorEvent &s) {
  if (!event_queue) return false;
  Event e = {};
  e.type = EVENT_SENSOR;
  e.reading = s;
  return xQueueSend(event_queue, &e, 0) == pdTRUE;
}
