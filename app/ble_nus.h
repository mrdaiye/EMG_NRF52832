#ifndef BLE_NUS_H__
#define BLE_NUS_H__

#include <stdint.h>
#include <stdbool.h>
#include "sdk_config.h"
#include "ble.h"
#include "ble_srv_common.h"
#include "nrf_sdh_ble.h"
#include "ble_link_ctx_manager.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BLE_UUID_NUS_RX_CHAR 0xFFF2  // 通用Write
#define BLE_UUID_NUS_TX_CHAR 0xFFF1  // 通用Notify

/**@brief   用于定义ble_nus实例的宏。
 *
 * @param     _name            实例的名称。
 * @param[in] _nus_max_clients 一次连接的最大NUS客户端数量。
 * @hideinitializer
 */
#define BLE_NUS_DEF(_name, _nus_max_clients)                                           \
  BLE_LINK_CTX_MANAGER_DEF(CONCAT_2(_name, _link_ctx_storage), (_nus_max_clients),     \
                           sizeof(ble_nus_client_context_t));                          \
  static ble_nus_t _name = { .p_link_ctx_storage =                                     \
                               &CONCAT_2(_name, _link_ctx_storage) };                  \
  NRF_SDH_BLE_OBSERVER(_name##_obs, BLE_NUS_BLE_OBSERVER_PRIO, ble_nus_on_ble_evt,     \
                       &_name)

// #define BLE_UUID_NUS_SERVICE 0x0001 /**< 北欧UART服务的UUID。 */
#define BLE_UUID_NUS_SERVICE 0xFFF0

#define OPCODE_LENGTH 1
#define HANDLE_LENGTH 2

/**@brief   北欧UART业务模块可以向对端传输的最大数据长度（以字节为单位）*/
#if defined(NRF_SDH_BLE_GATT_MAX_MTU_SIZE) && (NRF_SDH_BLE_GATT_MAX_MTU_SIZE != 0)
#define BLE_NUS_MAX_DATA_LEN                                                           \
  (NRF_SDH_BLE_GATT_MAX_MTU_SIZE - OPCODE_LENGTH - HANDLE_LENGTH)
#else
#define BLE_NUS_MAX_DATA_LEN (BLE_GATT_MTU_SIZE_DEFAULT - OPCODE_LENGTH - HANDLE_LENGTH)
#warning NRF_SDH_BLE_GATT_MAX_MTU_SIZE is not defined.
#endif

typedef struct {
  uint8_t*     pTxBuf;
  uint16_t     tx_handler;
  uint16_t     txDataSize;   // 待发送数据总长度
  uint16_t     txDataCount;  // 已发送数据长度
  bool         bNotifyed;
  __IO uint8_t useCount;
} tx_ctl_t;

extern tx_ctl_t stDataNotify;

/**@brief  NUS UART服务事件类型。 */
typedef enum {
  BLE_NUS_EVT_RX_DATA,      /**< 接收到的数据。*/
  BLE_NUS_EVT_TX_RDY,       /**< 服务已准备好接受要传输的新数据*/
  BLE_NUS_EVT_CONNECTED,    /**< LZZ ADD: NUS服务已连接 */
  BLE_NUS_EVT_COMM_STARTED, /**< 已启用通知功能。 */
  BLE_NUS_EVT_COMM_STOPPED, /**< 通知已禁用。*/
  // BLE_NUS_FALG_START,       /*<自定义外设开关flag>*/
} ble_nus_evt_type_t;

/* ble_nus_t类型的前向声明。*/
typedef struct ble_nus_s ble_nus_t;

/**@brief   北欧UART服务@ref BLE_NUS_EVT_RX_DATA事件数据。
 *
 * @details 当@ref BLE_NUS_EVT_RX_DATA发生时，这个结构被传递给一个事件。
 */
typedef struct {
  uint8_t const* p_data; /**<指向存放接收到数据的缓冲区的指针。 */
  uint16_t       length; /**<接收数据的长度。*/
} ble_nus_evt_rx_data_t;

/**@brief 北欧UART服务客户端上下文结构。
 *
 * @details 此结构包含与主机相关的状态上下文。
 */
typedef struct {
  bool is_notification_enabled; /**< 变量，用于指示对等方是否已启用rx字符的通知
                                 */
} ble_nus_client_context_t;

/**@brief  北欧UART服务事件结构。
 *
 * @details 此结构被传递给来自服务的事件。
 */
typedef struct {
  ble_nus_evt_type_t        type;        /**< 事件类型。 */
  ble_nus_t*                p_nus;       /**< 指向实例的指针。 instance. */
  uint16_t                  conn_handle; /**< 连接句柄。 */
  ble_nus_client_context_t* p_link_ctx;  /**< 指向链接上下文的指针。 */
  union {
    ble_nus_evt_rx_data_t rx_data; /**< @ref BLE_NUS_EVT_RX_DATA event data. */
  } params;

  ble_gatts_evt_write_t const* p_evt_write;
} ble_nus_evt_t;

/**@brief 北欧UART服务事件处理程序类型。*/
typedef void (*ble_nus_data_handler_t)(ble_nus_evt_t* p_evt);

/**@brief  北欧UART服务初始化结构。
 *
 * @details 该结构包含服务的初始化信息。应用程序必须填充此结构并使用@ref
 * ble_nus_init函数将其传递给服务。
 */
typedef struct {
  ble_nus_data_handler_t data_handler; /**< 为处理接收到的数据而调用的事件处理程序。 */
} ble_nus_init_t;

/**@brief  北欧UART服务结构。
 *
 * @details 此结构包含与服务相关的状态信息。
 */
struct ble_nus_s {
  uint8_t                  uuid_type;      /**< 北欧UART服务基础UUID的UUID类型。 */
  uint16_t                 service_handle; /**< 北欧UART服务手柄（由SoftDevice提供）. */
  ble_gatts_char_handles_t tx_handles;     /**<与TX特性相关的句柄（由SoftDevice提供） */
  ble_gatts_char_handles_t rx_handles;     /**<与RX特性相关的句柄（由SoftDevice提供） */
  blcm_link_ctx_storage_t* const
    p_link_ctx_storage; /**<指向上下文存储的指针，指向所有当前连接及其上下文的句柄。*/
  ble_nus_data_handler_t data_handler; /**< 为处理接收到的数据而调用的事件处理程序。 */
};

/**@brief   初始化北欧UART服务的功能。
 *
 * @param[out] p_nus      北欧UART服务结构。此结构必须由应用程序提供。
 *                        它由这个函数初始化，稍后将用于标识这个特定的服务实例
 *
 * @param[in] p_nus_init  初始化服务所需的信息。
 *
 * @retval NRF_SUCCESS 如果服务已成功初始化。否则，返回错误码。
 *
 * @retval NRF_ERROR_NULL 如果指针p_nus或p_nus_init为NULL。
 */
uint32_t ble_nus_init(ble_nus_t* p_nus, ble_nus_init_t const* p_nus_init);

/**@brief  处理北欧UART服务BLE事件的函数
 *
 * @details 北欧UART服务期望应用程序在每次从SoftDevice接收到事件时调用这个函数。
 * 如果事件相关，此函数将处理该事件，并在必要时调用应用程序的Nordic UART
 * Service事件处理程序。
 *
 * @param[in] p_ble_evt     Event received from the SoftDevice.
 * @param[in] p_context     Nordic UART Service structure.
 */
void ble_nus_on_ble_evt(ble_evt_t const* p_ble_evt, void* p_context);

/**@brief   向对等体发送数据的功能。
 *
 * @details 该函数将输入字符串作为RX特征通知发送给对等体。
 *
 *
 * @param[in]     p_nus       指向北欧UART服务结构的指针。
 * @param[in]     p_data      要发送的字符串。
 * @param[in,out] p_length    字符串的长度。发送的字节数。
 * @param[in]     conn_handle 目标客户端的连接句柄。
 *
 * @retval NRF_SUCCESS如果字符串发送成功。否则，返回错误码。
 */
uint32_t ble_nus_data_send(ble_nus_t* p_nus, uint8_t* p_data, uint16_t* p_length,
                           uint16_t conn_handle, uint16_t tx_handle);

void app_nus_data_send(uint8_t* pData, uint16_t length);

extern tx_ctl_t stDataNotify;

bool app_nus_get_rdy(void);
void app_nus_state_clear(void);
void app_nus_service_init(void);

#ifdef __cplusplus
}
#endif

#endif  // BLE_NUS_H__

/** @} */
