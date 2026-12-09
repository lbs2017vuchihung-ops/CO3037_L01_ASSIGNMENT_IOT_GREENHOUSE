#include "fan_driver.h"
#include "config.h"
static bool fan_state = false;
void fan_init() {
  digitalWrite(RELAY_FAN_PIN, !RELAY_ACTIVE_LEVEL);
  pinMode(RELAY_FAN_PIN, OUTPUT);
  fan_state = false;
}
void fan_set_state(bool on) {
  if (fan_state == on) return;
  fan_state = on;
  digitalWrite(RELAY_FAN_PIN, on ? RELAY_ACTIVE_LEVEL : !RELAY_ACTIVE_LEVEL);
}
bool fan_get_state() { return fan_state; }
