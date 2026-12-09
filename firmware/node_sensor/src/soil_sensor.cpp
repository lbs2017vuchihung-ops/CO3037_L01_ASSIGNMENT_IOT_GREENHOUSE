#include "soil_sensor.h"
#include "config.h"

void soil_init() {
  pinMode(SOIL_MOISTURE_PIN, INPUT);
  analogReadResolution(12);
}

int soil_read_percent() {
  long tongGiaTri = 0;
  for (int i = 0; i < 20; i++) {
    tongGiaTri += analogRead(SOIL_MOISTURE_PIN);
    delay(10);
  }
  int giaTriTrungBinh = tongGiaTri / 20;
  int phanTram = map(giaTriTrungBinh, SOIL_DRY_VALUE, SOIL_WET_VALUE, 0, 100);
  return constrain(phanTram, 0, 100);
}