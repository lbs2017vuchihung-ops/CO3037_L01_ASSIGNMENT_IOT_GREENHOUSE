#include "light_sensor.h"
#include "config.h"
#include <Wire.h>
#include <BH1750.h>
#include <math.h>

static BH1750 lightMeter(BH1750_I2C_ADDR);
static bool bh1750_ready = false;

void light_init() {
  delay(50);
  bh1750_ready = lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE_2, BH1750_I2C_ADDR, &Wire);
}

int light_read_percent() {
  if (!bh1750_ready) {
    bh1750_ready = lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE_2, BH1750_I2C_ADDR, &Wire);
    if (!bh1750_ready) return -1;
  }

  float lux = lightMeter.readLightLevel();
  if (!isfinite(lux) || lux < 0.0f) return -1;
  if (lux == 0.0f) return 0;

  // Quy đổi theo thang Logarit: nhạy ở vùng ánh sáng yếu, không bị bão hòa sớm ngoài nắng
  float pct = (log10f(lux + 1.0f) / log10f((float)LIGHT_MAX_LUX + 1.0f)) * 100.0f;
  return constrain((int)pct, 0, 100);
}