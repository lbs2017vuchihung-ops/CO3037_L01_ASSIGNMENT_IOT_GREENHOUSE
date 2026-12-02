#include <Arduino.h>
#include "config.h"
#include "espnow.h"
#include "dht20_sensor.h"
#include "soil_sensor.h"
#include "npk_sensor.h"
#include "light_sensor.h"
#include "actuator.h"
#include "fan_driver.h"
#include <WiFi.h>

void on_remote_command(PumpLevel target_level, bool set_fan, bool auto_mode)
{
  actuator_set_auto_mode(auto_mode);
  actuator_set_level(target_level);
  fan_set_auto_mode(auto_mode);
  fan_set_state(set_fan);
}

void setup()
{
  Serial.begin(115200);
  dht20_init();
  soil_init();
  npk_init();
  light_init();
  actuator_init();
  fan_init();

  espnow_sensor_init(CENTER_MAC_ADDR, WIFI_SSID);
  espnow_set_actuator_callback(on_remote_command);

  Serial.print("Dia chi MAC Node Sensor: ");
  Serial.println(WiFi.macAddress());
}

void loop()
{
  float t = dht20_read_temp();
  float h = dht20_read_hum();
  int soil = soil_read_percent();
  int light = light_read_percent();
  int n = npk_read_n();
  int p = npk_read_p();
  int k = npk_read_k();

  PumpLevel current_level = actuator_update(soil, t);
  bool current_fan = fan_update(t);

  espnow_pack_and_send(t, h, soil, light, n, p, k, current_level, current_fan);

  vTaskDelay(pdMS_TO_TICKS(2000));
}