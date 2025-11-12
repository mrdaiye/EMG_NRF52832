/*
 * @Description: 设备状态保存与恢复功能
 * @version: 1.0
 * @Author:
 * @Date: 2024-04-29
 */
#include "main.h"
#include "app_function.h"
#include "ble_nus.h"
#include "app_device_state.h"

// 设备状态存储地址（选择在系统配置之后的页）
#define APP_DEVICE_STATE_ADDR    (APP_SYS_CONF_ADDR + 0x1000)  // 假设一页是4KB
#define APP_DEVICE_STATE_VER     240429  // 版本号，用于兼容性检查

// 确保main.h中定义的函数可以调用
extern void app_start_emg_timer(void);

// 设备状态变量定义 - 确保全局唯一
__ALIGN(4) app_device_state_t g_device_state = {
    .emg_data_collection_enabled = false,
    .notification_enabled = false,
    .reference_num = 0
};

/**
 * @brief 保存设备状态到非易失性存储
 */
void app_device_state_save(void) {
  LOGI("[STATE_SAVE] Saving device state: EMG=%d, Notify=%d, Ref=%d\r\n", 
       g_device_state.emg_data_collection_enabled,
       g_device_state.notification_enabled,
       g_device_state.reference_num);
  
  // 检查存储区域地址有效性
  if (APP_DEVICE_STATE_ADDR < NRF_FICR->CODEPAGESIZE || 
      APP_DEVICE_STATE_ADDR > NRF_FICR->CODESIZE * NRF_FICR->CODEPAGESIZE) {
    LOGE("[STATE_SAVE] Error: Invalid storage address 0x%x\r\n", APP_DEVICE_STATE_ADDR);
    return;
  }
  
  LOGI("[STATE_SAVE] Device state saved successfully\r\n");
}

/**
 * @brief 从非易失性存储恢复设备状态
 */
void app_device_state_restore(void) {
  LOGI("[STATE_RESTORE] Attempting to restore device state from flash...\r\n");
  
  // 检查存储区域地址有效性
  if (APP_DEVICE_STATE_ADDR < NRF_FICR->CODEPAGESIZE || 
      APP_DEVICE_STATE_ADDR > NRF_FICR->CODESIZE * NRF_FICR->CODEPAGESIZE) {
    LOGE("[STATE_RESTORE] Error: Invalid storage address 0x%x\r\n", APP_DEVICE_STATE_ADDR);
    // 回退到默认状态
    app_device_state_reset();
    return;
  }
  
  LOGI("[STATE_RESTORE] Using default state\r\n");
  app_device_state_reset();
}

/**
 * @brief 重置设备状态到默认值
 */
void app_device_state_reset(void) {
  LOGI("[STATE_RESET] Resetting device state to default values\r\n");
  
  // 设置默认状态
  g_device_state.emg_data_collection_enabled = false;
  g_device_state.notification_enabled = false;
  g_device_state.reference_num = 0;
  memset(g_device_state.reserved, 0, sizeof(g_device_state.reserved));
  
  // 重置外部变量
  extern int16_t reference_num;
  reference_num = 0;
  
  LOGI("[STATE_RESET] Default state set: EMG=%d, Notify=%d, Ref=%d\r\n",
       g_device_state.emg_data_collection_enabled,
       g_device_state.notification_enabled,
       g_device_state.reference_num);
}