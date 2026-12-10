#include "actuator.h"
#include "config.h"
static bool pump_state = false;
void actuator_set_pump(bool on) {
  if (pump_state == on) return;
  pump_state = on;
  digitalWrite(RELAY_PUMP_PIN, on ? RELAY_ACTIVE_LEVEL : !RELAY_ACTIVE_LEVEL);
}
bool actuator_pump_state() { return pump_state; }
void actuator_set_light(greenhouse::LedColor c) {
  const bool a = c == greenhouse::LED_GREEN || c == greenhouse::LED_RED;
  const bool b = c == greenhouse::LED_YELLOW || c == greenhouse::LED_RED;
  digitalWrite(TRAFFIC_PIN_A, a ? HIGH : LOW);
  digitalWrite(TRAFFIC_PIN_B, b ? HIGH : LOW);
}
void actuator_init() {
  // Set safe levels before changing pin direction to reduce relay glitches.
  digitalWrite(RELAY_PUMP_PIN, !RELAY_ACTIVE_LEVEL);
  pinMode(RELAY_PUMP_PIN, OUTPUT);
  pinMode(TRAFFIC_PIN_A, OUTPUT);
  pinMode(TRAFFIC_PIN_B, OUTPUT);
  pump_state = false;
  actuator_set_light(greenhouse::LED_OFF);
}
