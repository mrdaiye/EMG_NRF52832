#ifndef PCA_1C1P_H
#define PCA_1C1P_H

#ifdef __cplusplus
extern "C" {
#endif

#include "nrf_gpio.h"

#define BLE_CENTRAL_STATE_PIN 17  // 作为主机端连接状态,输出  1：连接  0：断开
#define BLE_PERPH_STATE_PIN   19  // 作为外设时连接状态，输出，1：连接  0：断开
#define BLE_TRANS_PIN         22  // 透传模式控制，输入
#define BLE_POWER_ENABLE      27  // 电源控制引脚

#define LEDS_NUMBER 0  // 4

#define LED_START 19
#define LED_1     19
#define LED_2     19
#define LED_3     19
#define LED_4     19
#define LED_STOP  19

#define LEDS_ACTIVE_STATE 0

#define LEDS_INV_MASK LEDS_MASK

#define LEDS_LIST { LED_1, LED_2, LED_3, LED_4 }

#define BSP_LED_0 LED_1
#define BSP_LED_1 LED_2
#define BSP_LED_2 LED_3
#define BSP_LED_3 LED_4

#define BUTTONS_NUMBER 1  // 4

#define BUTTON_START 25
#define BUTTON_1     25
// #define BUTTON_2     25
// #define BUTTON_3     25
// #define BUTTON_4     25
#define BUTTON_STOP  25
#define BUTTON_PULL  NRF_GPIO_PIN_PULLUP

#define BUTTONS_ACTIVE_STATE 0

#define BUTTONS_LIST { BUTTON_1 }  //, BUTTON_2, BUTTON_3, BUTTON_4 }

#define BSP_BUTTON_0 BUTTON_1
// #define BSP_BUTTON_1 BUTTON_2
// #define BSP_BUTTON_2 BUTTON_3
// #define BSP_BUTTON_3 BUTTON_4

#define RX_PIN_NUMBER  14
#define TX_PIN_NUMBER  18
#define CTS_PIN_NUMBER 7
#define RTS_PIN_NUMBER 5
#define HWFC           true

#define SPIS_MISO_PIN 23  // SPI MISO signal.
#define SPIS_CSN_PIN  23  // SPI CSN signal.
#define SPIS_MOSI_PIN 23  // SPI MOSI signal.
#define SPIS_SCK_PIN  23  // SPI SCK signal.

#define SPIM0_SCK_PIN  22  // SPI clock GPIO pin number.
#define SPIM0_MOSI_PIN 22  // SPI Master Out Slave In GPIO pin number.
#define SPIM0_MISO_PIN 22  // SPI Master In Slave Out GPIO pin number.
#define SPIM0_SS_PIN   22  // SPI Slave Select GPIO pin number.

#define SPIM1_SCK_PIN  22  // SPI clock GPIO pin number.
#define SPIM1_MOSI_PIN 22  // SPI Master Out Slave In GPIO pin number.
#define SPIM1_MISO_PIN 22  // SPI Master In Slave Out GPIO pin number.
#define SPIM1_SS_PIN   22  // SPI Slave Select GPIO pin number.

#define SPIM2_SCK_PIN  22  // SPI clock GPIO pin number.
#define SPIM2_MOSI_PIN 22  // SPI Master Out Slave In GPIO pin number.
#define SPIM2_MISO_PIN 22  // SPI Master In Slave Out GPIO pin number.
#define SPIM2_SS_PIN   22  // SPI Slave Select GPIO pin number.

// serialization APPLICATION board - temp. setup for running serialized MEMU tests
#define SER_APP_RX_PIN  22  // UART RX pin number.
#define SER_APP_TX_PIN  24  // UART TX pin number.
#define SER_APP_CTS_PIN 2   // UART Clear To Send pin number.
#define SER_APP_RTS_PIN 22  // UART Request To Send pin number.

#define SER_APP_SPIM0_SCK_PIN  22  // SPI clock GPIO pin number.
#define SER_APP_SPIM0_MOSI_PIN 22  // SPI Master Out Slave In GPIO pin number
#define SER_APP_SPIM0_MISO_PIN 22  // SPI Master In Slave Out GPIO pin number
#define SER_APP_SPIM0_SS_PIN   22  // SPI Slave Select GPIO pin number
#define SER_APP_SPIM0_RDY_PIN  22  // SPI READY GPIO pin number
#define SER_APP_SPIM0_REQ_PIN  22  // SPI REQUEST GPIO pin number

// serialization CONNECTIVITY board
#define SER_CON_RX_PIN 22  // UART RX pin number.
#define SER_CON_TX_PIN 22  // UART TX pin number.
#define SER_CON_CTS_PIN                                                                \
  22  // UART Clear To Send pin number. Not used if HWFC is set to false.
#define SER_CON_RTS_PIN                                                                \
  22  // UART Request To Send pin number. Not used if HWFC is set to false.

#define SER_CON_SPIS_SCK_PIN  22  // SPI SCK signal.
#define SER_CON_SPIS_MOSI_PIN 22  // SPI MOSI signal.
#define SER_CON_SPIS_MISO_PIN 22  // SPI MISO signal.
#define SER_CON_SPIS_CSN_PIN  22  // SPI CSN signal.
#define SER_CON_SPIS_RDY_PIN  22  // SPI READY GPIO pin number.
#define SER_CON_SPIS_REQ_PIN  22  // SPI REQUEST GPIO pin number.

#define SER_CONN_CHIP_RESET_PIN 11  // Pin used to reset connectivity chip

// Arduino board mappings
#define ARDUINO_SCL_PIN  22  // SCL signal pin
#define ARDUINO_SDA_PIN  22  // SDA signal pin
#define ARDUINO_AREF_PIN 22  // Aref pin
#define ARDUINO_13_PIN   22  // Digital pin 13
#define ARDUINO_12_PIN   22  // Digital pin 12
#define ARDUINO_11_PIN   22  // Digital pin 11
#define ARDUINO_10_PIN   22  // Digital pin 10
#define ARDUINO_9_PIN    22  // Digital pin 9
#define ARDUINO_8_PIN    22  // Digital pin 8

#define ARDUINO_7_PIN 22  // Digital pin 7
#define ARDUINO_6_PIN 22  // Digital pin 6
#define ARDUINO_5_PIN 22  // Digital pin 5
#define ARDUINO_4_PIN 22  // Digital pin 4
#define ARDUINO_3_PIN 22  // Digital pin 3
#define ARDUINO_2_PIN 22  // Digital pin 2
#define ARDUINO_1_PIN 22  // Digital pin 1
#define ARDUINO_0_PIN 22  // Digital pin 0

#define ARDUINO_A0_PIN 3   // Analog channel 0
#define ARDUINO_A1_PIN 3   // Analog channel 1
#define ARDUINO_A2_PIN 4   // Analog channel 2
#define ARDUINO_A3_PIN 5   // Analog channel 3
#define ARDUINO_A4_PIN 28  // Analog channel 4
#define ARDUINO_A5_PIN 29  // Analog channel 5

#ifdef __cplusplus
}
#endif

#endif
