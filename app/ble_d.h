/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-11-26 18:10:42
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-12 15:37:08
 */
#ifndef BLE_D_H__
#define BLE_D_H__

typedef struct {
  ble_gap_addr_t address; /**< 设备地址。*/
} conn_peer_t;

// <s> DEVICE_NAME - 设备名称。将包含在广告数据中。
#ifndef DEVICE_NAME
#define DEVICE_NAME "EMG_LSM"
#endif

/* 连接参数更新的最大计数。  */
#define MAX_CONN_PARAMS_UPDATE_COUNT 3

/* 当请求不支持的特性时回复。 */
#define APP_FEATURE_NOT_SUPPORTED (BLE_GATT_STATUS_ATTERR_APP_BEGIN + 2)

/* 从启动事件（连接或通知开始）到第一次调用Sd_ble_gap_conn_param_update的时间（5秒）。*/
#define FIRST_CONN_PARAMS_UPDATE_DELAY APP_TIMER_TICKS(5000)

/* 第一次调用后每次调用sd_ble_gap_conn_param_update之间的时间（30秒）. */
#define NEXT_CONN_PARAMS_UPDATE_DELAY APP_TIMER_TICKS(30000)

#define PERIPHERAL_ADVERTISING_LED BSP_BOARD_LED_0
#define PERIPHERAL_CONNECTED_LED   BSP_BOARD_LED_1

uint32_t app_ble_start_adv();

void on_adv_evt(ble_adv_evt_t ble_adv_evt);

void on_ble_peripheral_evt(ble_evt_t const* p_ble_evt);

void on_conn_params_evt(ble_conn_params_evt_t* p_evt);

void conn_params_init(void);
void gap_params_init(void);
void advertising_init(void);

void gatt_init(void);

#endif
