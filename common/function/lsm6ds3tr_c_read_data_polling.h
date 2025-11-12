/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-12-04 16:47:12
 * @LastEditors: DaiYe
 * @LastEditTime: 2024-12-12 14:56:44
 */
#ifndef LSM6DS3TR_C_READ_DATA_POLLING_H
#define LSM6DS3TR_C_READ_DATA_POLLING_H

#include "main.h"

void    twi_master_init(void);
int32_t platform_write(uint8_t reg, uint8_t* bufp, uint16_t len);
int32_t platform_read(uint8_t reg, uint8_t* bufp, uint16_t len);
void    tx_com(uint8_t* tx_buffer, uint16_t len);
int32_t platform_write(uint8_t reg, uint8_t* bufp, uint16_t len);
int32_t platform_read(uint8_t reg, uint8_t* bufp, uint16_t len);
void    tx_com(uint8_t* tx_buffer, uint16_t len);
void    platform_init(void);
void    I2C_Enable(void);
void    I2C_Disable(void);
void    lsm_sensor_timeout_handler(void* arg);
#endif
