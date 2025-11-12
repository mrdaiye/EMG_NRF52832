/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-11-26 18:10:42
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-04-17 10:57:26
 */
#ifndef SERIAL_PORT_H__
#define SERIAL_PORT_H__

#include <stdint.h>
#include <stdbool.h>
#include "nrf_drv_uart.h"
#include "app_fifo.h"
#include "nrf_fstorage_sd.h"
#include "app_util_platform.h"

void app_serialport_send(uint8_t* pData, uint16_t usLen);

void app_periph_proto_pkg(uint8_t cmd, uint8_t* pBuf, uint32_t len);

void app_cent_cmd_pkg(uint8_t cmd, uint8_t* pBuf, uint32_t len);

void app_uart_data_proc(uint8_t* pData, uint32_t iLen);

void app_uart_proc(void* p_context);

void app_serialport_init(void);

void serialplot_cent_pkg(uint8_t* pBuf, uint32_t len);

#endif  // SERIAL_PORT_H__
