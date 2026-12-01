#pragma once
#include <Arduino.h>

void dht20_init();
float dht20_read_temp();
float dht20_read_hum();