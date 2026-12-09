
#include <Arduino.h>
#include "soil_sensor.h"
#include "config.h"

void soil_init() {
    pinMode(SOIL_MOISTURE_PIN, INPUT);
    analogReadResolution(12);
}

bool soil_read_percent(int &out_percent) {

    // Doc ADC truc tiep, khong filter
    int raw = analogRead(SOIL_MOISTURE_PIN);

    // Chuyen ADC sang 0-100%
    if (SOIL_DRY_VALUE == SOIL_WET_VALUE) {
        out_percent = -1;
        return false;
    }

    int percent = map(
        raw,
        SOIL_DRY_VALUE,
        SOIL_WET_VALUE,
        0,
        100
    );

    // Gioi han 0-100%
    out_percent = constrain(percent, 0, 100);

    // Debug
    Serial.printf(
        "[SOIL] ADC: %d | Moisture: %d%%\n",
        raw,
        out_percent
    );

    return true;
}
