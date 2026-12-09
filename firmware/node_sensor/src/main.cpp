#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "espnow.h"
#include "dht20_sensor.h"
#include "soil_sensor.h"
#include "npk_sensor.h"
#include "light_sensor.h"
#include "actuator.h"
#include "fan_driver.h"
#include "control_manager.h"

// Đọc cảm biến trong task riêng (ưu tiên thấp) vì các lệnh đọc có thể bị block,
// không được làm trễ control_task (ưu tiên cao) đang điều khiển relay.
// Kết quả đọc được đẩy qua queue; control_task gom lại và gửi telemetry V1 cho Node Center.
static void sensor_task(void *) {
  uint32_t dht_at = 0;
  uint32_t soil_at = 0;
  uint32_t light_at = 0;
  uint32_t npk_at = 0;

  Serial.println("[SENSOR TASK] Started!");

  for (;;) {
    const uint32_t now = millis();
    SensorEvent event = {};

    // 1. DHT20 - nhiệt độ & độ ẩm không khí
    if (dht_at == 0 || now - dht_at >= SAMPLE_DHT_MS) {
      dht_at = now;
      event = {};
      event.type = SENSOR_DHT;
      event.valid = dht20_read(event.temperature, event.humidity);
      event.measured_at_ms = millis();
      control_enqueue_sensor(event);
#if SENSOR_DEBUG_LOG
      if (event.valid) Serial.printf("[DHT20] Temperature: %.2f C | Air Humidity: %.2f %%\n", event.temperature, event.humidity);
      else Serial.println("[DHT20] ERROR: Read failed!");
#endif
    }

    // 2. Độ ẩm đất (capacitive, analog)
    if (soil_at == 0 || now - soil_at >= SAMPLE_SOIL_MS) {
      soil_at = now;
      event = {};
      event.type = SENSOR_SOIL;
      int soil_pct = -1;
      event.valid = soil_read_percent(soil_pct);
      event.soil = soil_pct;
      event.measured_at_ms = millis();
      control_enqueue_sensor(event);
#if SENSOR_DEBUG_LOG
      if (!event.valid) Serial.println("[SOIL] ERROR: Read failed / chua hieu chuan ADC!");
#endif
    }

    // 3. BH1750 - ánh sáng (%)
    if (light_at == 0 || now - light_at >= SAMPLE_LIGHT_MS) {
      light_at = now;
      event = {};
      event.type = SENSOR_LIGHT;
      const int light = light_read_percent();
      event.valid = (light >= 0 && light <= 100);
      event.light = light;
      event.measured_at_ms = millis();
      control_enqueue_sensor(event);
#if SENSOR_DEBUG_LOG
      if (event.valid) Serial.printf("[BH1750] Light: %d %%\n", light);
      else Serial.println("[BH1750] ERROR: Read failed!");
#endif
    }

    // 4. NPK - RS485 Modbus (đọc thưa vì cảm biến đổi chậm)
    if (npk_at == 0 || now - npk_at >= SAMPLE_NPK_MS) {
      npk_at = now;
      event = {};
      event.type = SENSOR_NPK;
      event.valid = npk_read_all(event.nitrogen, event.phosphorus, event.potassium);
      event.measured_at_ms = millis();
      control_enqueue_sensor(event);
#if SENSOR_DEBUG_LOG
      if (event.valid) Serial.printf("[NPK] N: %d | P: %d | K: %d (mg/kg)\n", (int)event.nitrogen, (int)event.phosphorus, (int)event.potassium);
      else Serial.println("[NPK] ERROR: RS485 read failed!");
#endif
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println();
  Serial.println("================================");
  Serial.println("  SMART GREENHOUSE - NODE SENSOR");
  Serial.println("  Giao thuc ESP-NOW V1 (Node Center)");
  Serial.println("================================");

  // Relay phải về trạng thái TẮT trước mọi thứ khác.
  actuator_init();
  fan_init();

  dht20_init();
  soil_init();
  npk_init();
  light_init();

  if (!control_manager_start()) {
    Serial.println("[FATAL] Control queue/task unavailable. Relays remain OFF.");
    for (;;) delay(1000);
  }

  const bool radio = espnow_sensor_init(CENTER_MAC_ADDR, WIFI_SSID);
  Serial.printf("[ESP-NOW] %s\n", radio ? "READY" : "OFFLINE");
  Serial.printf("[MAC] Node Sensor: %s  (dien vao SLAVE_MAC cua Node Center)\n", WiFi.macAddress().c_str());

  if (xTaskCreate(sensor_task, "GreenhouseSensors", 6144, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("[FATAL] Sensor task unavailable; automation stays fail-safe.");
  }
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
