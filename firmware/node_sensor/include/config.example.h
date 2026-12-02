#pragma once
#include <Arduino.h>

// 1. XY-K485 & Soil NPK Storage (UART1)
#define NPK_TX_PIN            43
#define NPK_RX_PIN            44
#define NPK_BAUD_RATE         9600
#define NPK_SLAVE_ID          1
#define NPK_REG_START         0x001E
#define NPK_REG_COUNT         3

// 2. Bus I2C chung (DHT20 + BH1750FVI)
#define I2C_SDA_PIN           11
#define I2C_SCL_PIN           12
#define BH1750_I2C_ADDR       0x23

// 3. Cảm biến độ ẩm đất Capacitive v1.2 (Analog)
#define SOIL_MOISTURE_PIN     1     // A0 trên Yolo UNO
#define SOIL_DRY_VALUE        3200  // Giá trị ADC khô
#define SOIL_WET_VALUE        1400  // Giá trị ADC ướt

// 4. Relay 2 kênh (Máy bơm R385 & Quạt 5V) + Đèn giao thông
#define RELAY_PUMP_PIN        8     // D5
#define RELAY_FAN_PIN         9     // D6
#define RELAY_ACTIVE_LEVEL    LOW   // Đổi thành HIGH nếu relay kích mức cao

#define LED_GREEN_PIN         10    // D7
#define LED_YELLOW_PIN        17    // D8
#define LED_RED_PIN           18    // D9
