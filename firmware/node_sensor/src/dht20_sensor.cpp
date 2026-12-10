#include "dht20_sensor.h"
#include "config.h"
#include <Wire.h>
#include <DHT20.h>
#include <math.h>
static DHT20 dht20(&Wire);
void dht20_init() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  dht20.begin();
}
bool dht20_read(float &temperature, float &humidity) {
  if (dht20.read() != DHT20_OK) return false;
  const float t = dht20.getTemperature();
  const float h = dht20.getHumidity();
  if (!isfinite(t) || !isfinite(h) || t < -20.0f || t > 80.0f || h < 0.0f || h > 100.0f) return false;
  temperature = t;
  humidity = h;
  return true;
}
