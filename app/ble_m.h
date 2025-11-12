#ifndef BLE_M_H__
#define BLE_M_H__

#include <stdbool.h>
#include <stdlib.h>
#include "ble_gap.h"
#include "ble_gattc.h"
#include "sdk_config.h"
#include "ble_advertising.h"
#include "peer_manager.h"

#define MIN_CONNECTION_INTERVAL                                                        \
  (uint16_t)MSEC_TO_UNITS(NRF_BLE_SCAN_MIN_CONNECTION_INTERVAL, UNIT_1_25_MS)

#define MAX_CONNECTION_INTERVAL                                                        \
  (uint16_t)MSEC_TO_UNITS(NRF_BLE_SCAN_MAX_CONNECTION_INTERVAL, UNIT_1_25_MS)

#define SUPERVISION_TIMEOUT                                                            \
  (uint16_t)MSEC_TO_UNITS(NRF_BLE_SCAN_SUPERVISION_TIMEOUT, UNIT_10_MS)

#define NRF_BLE_LINK_COUNT                                                             \
  (NRF_SDH_BLE_PERIPHERAL_LINK_COUNT + NRF_SDH_BLE_CENTRAL_LINK_COUNT)

#define APP_BLE_CONN_CFG_TAG  1
#define CENTRAL_SCANNING_LED  BSP_BOARD_LED_0
#define CENTRAL_CONNECTED_LED BSP_BOARD_LED_1

#define L2CAP_HDR_LEN   4 /**< L2CAP头的长度，单位是字节。 */
#define UUID_STRING_LEN 5 /**< UUID uint16_t字符串长度。 */
/* 在128位UUID中标识16个UUID的2字节位置。 */
#define UUID_16_POS     12
/* 声明式句柄读取响应数据中128位UUID的偏移量。*/
#define UUID_128_OFFSET 3

/**@brief   应用程序BLE事件处理程序的优先级。
 * @note    此值无需修改。
 */
#define APP_BLE_OBSERVER_PRIO 1
#define MAX_DEV_ADV_DATA      63

// <o> DEVICE_NAME_MAX_SIZE - Max device name length.
#ifndef DEVICE_NAME_MAX_SIZE
#define DEVICE_NAME_MAX_SIZE 20
#endif

// <o> DEVICE_TO_FIND_MAX - 扫描过程中可找到的最大设备数。
#ifndef DEVICE_TO_FIND_MAX
#define DEVICE_TO_FIND_MAX 16
#endif

typedef struct {
  // uint8_t addr[BLE_GAP_ADDR_LEN];
  char           dev_name[DEVICE_NAME_MAX_SIZE]; /**< 设备名称。. */
  ble_gap_addr_t addr;                           /**< 设备地址. */
  bool           is_not_empty;                   /**< 表示该结构不为空。. */
  uint8_t        adv_data[MAX_DEV_ADV_DATA];
  uint8_t        adv_data_len;
  int            rssi;
} scanned_device_t;

typedef struct {
  uint8_t* p_data;   /**< 数据指针。 */
  uint16_t data_len; /**< 数据长度。 */
} data_t;

typedef struct {
  ble_uuid_t            uuid;             /**< 特征的UUID。 */
  uint16_t              decl_handle;      /**< 特征声明句柄。 */
  uint16_t              value_handle;     /**< 特征值句柄。 */
  uint16_t              cccd_desc_handle; /**< cccd描述符的句柄。*/
  ble_gatt_char_props_t char_props;       /**< GATT 特征属性。 */
} char_data_t;

// 存储所有发现的特征的数据的结构。
typedef struct {
  char_data_t char_data[MAX_CHARACTERISTIC_COUNT]; /**< 特征数据。 */
  uint8_t     count;                               /**< 特征数量。 */
} srv_char_t;

// 存储所有发现服务数据的结构。
typedef struct {
  uint8_t  addr[BLE_GAP_ADDR_LEN]; /**< 设备地址。 */
  bool     connected;              /**< 是否已连接. */
  char     __PAD;
  char     dev_name[DEVICE_NAME_MAX_SIZE]; /**< 设备名称。 */
  uint16_t char_disc_offset;
  uint16_t srv_disc_offset;

  ble_gattc_service_t services[MAX_SERVICE_COUNT]; /**< 找到的服务的数据。 */
  uint32_t            service_count;               /**< 找到的服务的计数。 */
  srv_char_t          chars;                       /**< 保存本连接设备所有的特征ID */
  uint16_t            hConn;
} device_srv_t;

extern volatile int m_connected_count;

void app_scan_start(void);

void scan_device_info_clear(void);
void scan_management(void* p_context);
void app_scan_stop(void);
void on_ble_central_evt(ble_evt_t const* p_ble_evt);
void scan_start(void);
void app_ble_init(void);
int  app_char_read(uint8_t* pMac, uint16_t usChar);
int  app_write_data(uint8_t* pMac, uint16_t usChar, uint8_t* pData, uint16_t len);
int  app_ble_attr_conf(uint8_t* pAddr, uint16_t usChar, int mode);
void app_scan_init(void);
int  app_ble_connect_dev(char* pName, uint8_t* pAddr);
int  app_ble_disconnect_dev(uint8_t* pAddr);
void app_wt_queue_timeout_clean(void);

void app_ble_get_rssi(void);

bool btm_tx_enqueue(uint16_t txChar, uint8_t* pData, uint16_t usLen);
void btm_tx_dequeue(void);
int  btm_cent_send_data(uint16_t usChar, uint8_t* pData, uint16_t len);

void btm_cent_unbond(void);
void btm_cent_restart_scan(void);
int  btm_wait_connect_dev(char* pName, uint8_t* pAddr);
void btm_cent_init(void);

#endif  // BLE_M_H_
