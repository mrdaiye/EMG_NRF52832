/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-11-29 14:20:18
 * @LastEditors: DaiYe
 * @LastEditTime: 2024-12-25 11:02:28
 */
#ifndef _APP_FUNCTION_H_
#define _APP_FUNCTION_H_

#include "main.h"

typedef struct {
  uint8_t EMG_error;  // 错误标准位
  uint8_t Cell_error;
} All_flag;

extern All_flag my_flag;
void            peripheral_init(void);
void            lsm_init(void);
void            lsm6ds3tr_c_read_data_polling(void);
void            cell_detection(void);
void            emg_detection(void);
void            emg_sensor_timeout_handler(void* arg);

void nus_rx_pack_proc(uint8_t* pData, uint32_t iLen);

#endif
