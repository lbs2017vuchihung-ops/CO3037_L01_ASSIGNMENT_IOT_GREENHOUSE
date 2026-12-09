#pragma once
#include <Arduino.h>
void npk_init();
bool npk_read_all(int16_t &nitrogen, int16_t &phosphorus, int16_t &potassium);
