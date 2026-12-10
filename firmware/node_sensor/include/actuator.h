#pragma once
#include <Arduino.h>
#include "control_logic.h"
void actuator_init();
void actuator_set_pump(bool on);
bool actuator_pump_state();
void actuator_set_light(greenhouse::LedColor color);
