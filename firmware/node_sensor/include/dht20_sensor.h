#pragma once
#include <Arduino.h>
void dht20_init();
bool dht20_read(float &temp, float &humidity);
