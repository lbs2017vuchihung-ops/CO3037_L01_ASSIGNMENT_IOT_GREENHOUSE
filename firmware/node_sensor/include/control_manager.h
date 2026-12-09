#pragma once
#include <Arduino.h>
#include "espnow.h"

enum SensorEventType : uint8_t { SENSOR_DHT = 1, SENSOR_SOIL = 2, SENSOR_LIGHT = 3, SENSOR_NPK = 4 };
struct SensorEvent {
  SensorEventType type;
  uint8_t valid;
  float temperature;
  float humidity;
  int16_t soil;
  int16_t light;
  int16_t nitrogen;
  int16_t phosphorus;
  int16_t potassium;
  uint32_t measured_at_ms;
};

bool control_manager_start();
// Gọi từ callback ESP-NOW (không được chạm relay / Serial ở đó nên chỉ đẩy vào queue)
bool control_enqueue_command(const struct_command &command);
bool control_enqueue_sensor(const SensorEvent &reading);
