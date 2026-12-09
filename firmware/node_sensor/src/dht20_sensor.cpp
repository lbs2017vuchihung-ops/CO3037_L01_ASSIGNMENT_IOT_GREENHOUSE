#include "dht20_sensor.h"
#include "config.h"
#include <Wire.h>
#include <DHT20.h>

static DHT20 dht20(&Wire);
static float cached_temp = -1.0f;
static float cached_hum  = -1.0f;

void dht20_init() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  dht20.begin();
}

float dht20_read_temp() {
  if (dht20.read() == DHT20_OK) {
    cached_temp = dht20.getTemperature();
    cached_hum  = dht20.getHumidity();
  }
  return cached_temp;
}

float dht20_read_hum() {
  return cached_hum;
}