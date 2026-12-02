#pragma once
#include <Arduino.h>
#include "espnow.h"

void actuator_init();
void actuator_set_auto_mode(bool auto_mode);
void actuator_set_level(PumpLevel level);
void actuator_set_pump(bool turn_on);
PumpLevel actuator_update(int soil_percent,float temp);