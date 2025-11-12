/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2025-11-12 15:51:38
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-12 15:52:59
 */
/*
 * Copyright (c) 2024, 设备状态管理模块
 * 负责设备工作状态的保存、恢复和重置功能
 */

#ifndef APP_DEVICE_STATE_H__
#define APP_DEVICE_STATE_H__

#include <stdint.h>

// 设备状态结构体定义
typedef struct {
  uint8_t  emg_data_collection_enabled;  // 肌电数据采集启用标志
  uint8_t  notification_enabled;         // 通知启用标志
  uint16_t reference_num;                // 肌电参考值
  uint8_t  reserved[124];                // 预留空间，保证结构体大小为128字节对齐
} app_device_state_t;

// 全局设备状态变量外部声明
extern app_device_state_t g_device_state;

// 设备状态管理函数声明
void app_device_state_save(void);
void app_device_state_restore(void);
void app_device_state_reset(void);

#endif /* APP_DEVICE_STATE_H__ */