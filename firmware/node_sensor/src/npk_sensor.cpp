#include "npk_sensor.h"
#include "config.h"
#include <ModbusMaster.h>
static HardwareSerial npk_serial(1);
static ModbusMaster npk_node;
void npk_init() {
  npk_serial.begin(NPK_BAUD_RATE, SERIAL_8N1, NPK_RX_PIN, NPK_TX_PIN);
  npk_node.begin(NPK_SLAVE_ID, npk_serial);
}
bool npk_read_all(int16_t &n, int16_t &p, int16_t &k) {
  const uint8_t rc = npk_node.readHoldingRegisters(NPK_REG_START, NPK_REG_COUNT);
  if (rc != npk_node.ku8MBSuccess) return false;
  n = npk_node.getResponseBuffer(0);
  p = npk_node.getResponseBuffer(1);
  k = npk_node.getResponseBuffer(2);
  return true;
}
