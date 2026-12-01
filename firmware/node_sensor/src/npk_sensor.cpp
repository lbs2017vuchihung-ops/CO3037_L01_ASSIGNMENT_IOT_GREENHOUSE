#include "npk_sensor.h"
#include "config.h"
#include <ModbusMaster.h>

static HardwareSerial npkSerial(1);
static ModbusMaster npkNode;

static int cached_n = 0;
static int cached_p = 0;
static int cached_k = 0;

void npk_init() {
  npkSerial.begin(NPK_BAUD_RATE, SERIAL_8N1, NPK_RX_PIN, NPK_TX_PIN);
  npkNode.begin(NPK_SLAVE_ID, npkSerial);
}

int npk_read_n() {
  uint8_t result = npkNode.readHoldingRegisters(NPK_REG_START, NPK_REG_COUNT);
  if (result == npkNode.ku8MBSuccess) {
    cached_n = npkNode.getResponseBuffer(0);
    cached_p = npkNode.getResponseBuffer(1);
    cached_k = npkNode.getResponseBuffer(2);
  }
  return cached_n;
}

int npk_read_p() {
  return cached_p;
}

int npk_read_k() {
  return cached_k;
}