/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-11-26 18:10:42
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-19 16:10:23
 */
#include "sdk_common.h"
#include "app_serialport.h"
#include "ble_nus.h"
#include "ble_srv_common.h"
#include "main.h"
#include "app_function.h"

#define LOG_TAG "BLE_NUS"

/**< RX特性的最大长度（以字节为单位）。 */
#define BLE_NUS_MAX_RX_CHAR_LEN BLE_NUS_MAX_DATA_LEN

/**< TX特性的最大长度（单位：字节）。 */
#define BLE_NUS_MAX_TX_CHAR_LEN BLE_NUS_MAX_DATA_LEN

/**< BLE NUS 服务实例。*/
BLE_NUS_DEF(m_nus, NRF_SDH_BLE_TOTAL_LINK_COUNT);  // 最大客户端数量
// BLE_NUS_DEF(m_nus, 1);

#define NUS_TX_QUEUE 4
tx_ctl_t astNusTxCtl[NUS_TX_QUEUE];
uint8_t  aucNusTxBuf[NUS_TX_QUEUE][248];
tx_ctl_t stDataNotify;

/**@brief 函数，用于处理@ref BLE_GAP_EVT_CONNECTED 事件从SoftDevice发送。
 *
 *
 * @param[in] p_nus     北欧UART服务结构。
 * @param[in] p_ble_evt 指向从BLE堆栈接收到的事件的指针。
 */
static void on_connect(ble_nus_t* p_nus, ble_evt_t const* p_ble_evt) {
  ret_code_t                err_code;
  ble_nus_evt_t             evt;
  ble_gatts_value_t         gatts_val;
  uint8_t                   cccd_value[2];
  ble_nus_client_context_t* p_client = NULL;

  err_code = blcm_link_ctx_get(p_nus->p_link_ctx_storage,
                               p_ble_evt->evt.gap_evt.conn_handle, (void*)&p_client);
  if (err_code != NRF_SUCCESS) {
    LOGE("Link context for 0x%02X connection handle could not be fetched. ERR:0x%X\r\n",
         p_ble_evt->evt.gap_evt.conn_handle, err_code);
  }

  LOGD("p_client->is_notification_enabled:%d\r\n", p_client->is_notification_enabled);
  /* 检查主机的CCCD值，以通知是否准备好使用RX特性发送数据*/
  memset(&gatts_val, 0, sizeof(ble_gatts_value_t));
  gatts_val.p_value = cccd_value;
  gatts_val.len     = sizeof(cccd_value);
  gatts_val.offset  = 0;

  err_code = sd_ble_gatts_value_get(p_ble_evt->evt.gap_evt.conn_handle,
                                    p_nus->rx_handles.cccd_handle, &gatts_val);

  // if ((err_code == NRF_SUCCESS) && (p_nus->data_handler != NULL)
  //     && ble_srv_is_notification_enabled(gatts_val.p_value)) {
  if (p_client != NULL) {
    p_client->is_notification_enabled = true;
  }

  memset(&evt, 0, sizeof(ble_nus_evt_t));
  evt.type        = BLE_NUS_EVT_CONNECTED;
  evt.p_nus       = p_nus;
  evt.conn_handle = p_ble_evt->evt.gap_evt.conn_handle;
  evt.p_link_ctx  = p_client;

  p_nus->data_handler(&evt);
  // }
}

/**@brief 处理来自SoftDevice的@ref BLE_GATTS_EVT_WRITE事件
 *
 * @param[in] p_nus     北欧UART服务结构。
 * @param[in] p_ble_evt 指向从BLE堆栈接收到的事件的指针。
 */
static void on_write(ble_nus_t* p_nus, ble_evt_t const* p_ble_evt) {
  ret_code_t                   err_code;
  ble_nus_evt_t                evt;
  ble_nus_client_context_t*    p_client;
  ble_gatts_evt_write_t const* p_evt_write = &p_ble_evt->evt.gatts_evt.params.write;

  err_code = blcm_link_ctx_get(p_nus->p_link_ctx_storage,
                               p_ble_evt->evt.gatts_evt.conn_handle, (void*)&p_client);
  if (err_code != NRF_SUCCESS) {
    LOGE("Link context for 0x%02X connection handle could not be fetched.ERR:0x%X\r\n",
         p_ble_evt->evt.gatts_evt.conn_handle, err_code);
  }

  memset(&evt, 0, sizeof(ble_nus_evt_t));
  evt.p_nus       = p_nus;
  evt.conn_handle = p_ble_evt->evt.gatts_evt.conn_handle;
  evt.p_link_ctx  = p_client;
  evt.p_evt_write = p_evt_write;  // lzz ADD

  LOGD("Write_handle 0x%08X  cccd_handle 0x%08x.\r\n", p_evt_write->handle,
       p_nus->tx_handles.cccd_handle);
  if ((p_evt_write->handle == p_nus->tx_handles.cccd_handle)
      && (p_evt_write->len == 2)) {
    if (p_client != NULL) {
      if (ble_srv_is_notification_enabled(p_evt_write->data)) {
        p_client->is_notification_enabled = true;
        evt.type                          = BLE_NUS_EVT_COMM_STARTED;
      } else {
        p_client->is_notification_enabled = false;
        evt.type                          = BLE_NUS_EVT_COMM_STOPPED;
      }

      if (p_nus->data_handler != NULL) {
        p_nus->data_handler(&evt);
      }
    }
  } else if ((p_evt_write->handle == p_nus->rx_handles.value_handle)
             && (p_nus->data_handler != NULL)) {
    evt.type                  = BLE_NUS_EVT_RX_DATA;
    evt.params.rx_data.p_data = p_evt_write->data;
    evt.params.rx_data.length = p_evt_write->len;

    p_nus->data_handler(
      &evt);  // 调用data_handler函数处理接收的数据。data_handler是一个函数指针，指向的是nus_data_handler函数
  } else {
    // Do Nothing. This event is not relevant for this service.
  }
}

/**@brief 函数，用于处理 @ref 从SoftDevice获取的BLE_GATTS_EVT_HVN_TX_COMPLETE事件
 * .
 *
 * @param[in] p_nus     Nordic UART Service structure.
 * @param[in] p_ble_evt Pointer to the event received from BLE stack.
 */
static void on_hvx_tx_complete(ble_nus_t* p_nus, ble_evt_t const* p_ble_evt) {
  ret_code_t                err_code;
  ble_nus_evt_t             evt;
  ble_nus_client_context_t* p_client;

  err_code = blcm_link_ctx_get(p_nus->p_link_ctx_storage,
                               p_ble_evt->evt.gatts_evt.conn_handle, (void*)&p_client);
  if (err_code != NRF_SUCCESS) {
    LOGE("Link context for 0x%02X connection handle could not be fetched.\r\n",
         p_ble_evt->evt.gatts_evt.conn_handle);
    return;
  }

  if (p_client->is_notification_enabled) {
    memset(&evt, 0, sizeof(ble_nus_evt_t));
    evt.type        = BLE_NUS_EVT_TX_RDY;
    evt.p_nus       = p_nus;
    evt.conn_handle = p_ble_evt->evt.gatts_evt.conn_handle;
    evt.p_link_ctx  = p_client;

    p_nus->data_handler(&evt);
  }
}

void ble_nus_on_ble_evt(
  ble_evt_t const* p_ble_evt,
  void*            p_context) {  // 当主机写入数据，会触发ble_nus_on_ble_evt函数
  uint16_t conn_handle = p_ble_evt->evt.gap_evt.conn_handle;
  uint16_t role        = ble_conn_state_role(conn_handle);

  if ((role == BLE_GAP_ROLE_CENTRAL)  // 判断角色
      || (p_ble_evt->header.evt_id == BLE_GAP_EVT_ADV_REPORT)) {
    return;
  }

  if ((p_context == NULL) || (p_ble_evt == NULL)) {
    return;
  }

  ble_nus_t* p_nus = (ble_nus_t*)p_context;

  switch (p_ble_evt->header.evt_id) {
  case BLE_GAP_EVT_CONNECTED:
    on_connect(p_nus, p_ble_evt);
    break;

  case BLE_GATTS_EVT_WRITE:
    on_write(p_nus, p_ble_evt);
    break;

  case BLE_GATTS_EVT_HVN_TX_COMPLETE:
    on_hvx_tx_complete(p_nus, p_ble_evt);
    break;

  default:
    // No implementation needed.
    break;
  }
}

uint32_t ble_nus_init(ble_nus_t* p_nus, ble_nus_init_t const* p_nus_init) {
  ret_code_t            err_code;
  ble_uuid_t            ble_uuid;
  ble_add_char_params_t add_char_params;
  VERIFY_PARAM_NOT_NULL(p_nus);
  VERIFY_PARAM_NOT_NULL(p_nus_init);
  // 初始化服务结构。
  p_nus->data_handler = p_nus_init->data_handler;
  // notify
  // stDataNotify.bNotifyed = true;  // 开启notify（违规开启）
  // 添加服务。
  BLE_UUID_BLE_ASSIGN(ble_uuid, BLE_UUID_NUS_SERVICE);  // 服务uuid
  err_code = sd_ble_gatts_service_add(BLE_GATTS_SRVC_TYPE_PRIMARY, &ble_uuid,
                                      &p_nus->service_handle);  // 添加服务
  VERIFY_SUCCESS(err_code);
  // 添加RX特性。
  memset(&add_char_params, 0, sizeof(add_char_params));
  add_char_params.uuid                     = BLE_UUID_NUS_RX_CHAR;
  add_char_params.uuid_type                = p_nus->uuid_type;
  add_char_params.max_len                  = BLE_NUS_MAX_RX_CHAR_LEN;
  add_char_params.init_len                 = sizeof(uint8_t);
  add_char_params.is_var_len               = true;
  add_char_params.char_props.write         = 1;
  add_char_params.char_props.write_wo_resp = 1;

  add_char_params.read_access  = SEC_OPEN;
  add_char_params.write_access = SEC_OPEN;

  err_code =
    characteristic_add(p_nus->service_handle, &add_char_params, &p_nus->rx_handles);
  if (err_code != NRF_SUCCESS) {
    return err_code;
  }

  // 添加TX特性。
  /**@snippet 【为SoftDevice添加专有特性】 */
  memset(&add_char_params, 0, sizeof(add_char_params));
  add_char_params.uuid              = BLE_UUID_NUS_TX_CHAR;
  add_char_params.uuid_type         = p_nus->uuid_type;
  add_char_params.max_len           = BLE_NUS_MAX_TX_CHAR_LEN;
  add_char_params.init_len          = sizeof(uint8_t);
  add_char_params.is_var_len        = true;
  add_char_params.char_props.notify = 1;

  add_char_params.read_access       = SEC_OPEN;
  add_char_params.write_access      = SEC_OPEN;
  add_char_params.cccd_write_access = SEC_OPEN;

  err_code =
    characteristic_add(p_nus->service_handle, &add_char_params, &p_nus->tx_handles);
  if (err_code != NRF_SUCCESS) {
    return err_code;
  }
  return err_code;
}

uint32_t ble_nus_data_send(ble_nus_t* p_nus, uint8_t* p_data, uint16_t* p_length,
                           uint16_t conn_handle, uint16_t tx_handle) {
  ret_code_t                err_code;
  ble_gatts_hvx_params_t    hvx_params;
  ble_nus_client_context_t* p_client;

  VERIFY_PARAM_NOT_NULL(p_nus);

  err_code =
    blcm_link_ctx_get(p_nus->p_link_ctx_storage, conn_handle, (void*)&p_client);
  VERIFY_SUCCESS(err_code);

  if ((conn_handle == BLE_CONN_HANDLE_INVALID) || (p_client == NULL)) {
    return NRF_ERROR_NOT_FOUND;
  }

  if (!p_client->is_notification_enabled) {
    return NRF_ERROR_INVALID_STATE;
  }

  if (*p_length > BLE_NUS_MAX_DATA_LEN) {
    return NRF_ERROR_INVALID_PARAM;
  }

  memset(&hvx_params, 0, sizeof(hvx_params));

  hvx_params.handle = tx_handle;
  hvx_params.p_data = p_data;
  hvx_params.p_len  = p_length;
  hvx_params.type   = BLE_GATT_HVX_NOTIFICATION;

  return sd_ble_gatts_hvx(conn_handle, &hvx_params);
}

bool app_nus_get_rdy(void) {
  for (int i = 0; i < NUS_TX_QUEUE; i++) {
    if (astNusTxCtl[i].useCount == 0) {
      return true;
    }
  }

  return false;
}

static uint32_t ble_nus_tx_data(tx_ctl_t* pTxCtl) {
  uint32_t uiRet = 0;
  uint16_t usLen;

  do {
    if (pTxCtl->txDataSize <= g_stRt.bleMaxMtu) {
      usLen = pTxCtl->txDataSize;
      uiRet = ble_nus_data_send(&m_nus, pTxCtl->pTxBuf + pTxCtl->txDataCount, &usLen,
                                g_stRt.hBleConn, pTxCtl->tx_handler);
      if (uiRet == NRF_SUCCESS) {
        pTxCtl->txDataSize  = 0;
        pTxCtl->txDataCount = 0;
        pTxCtl->useCount++;
        break;
      } else {
        LOGE("TX ERROR\r\n");
      }
    } else {
      usLen = g_stRt.bleMaxMtu;
      uiRet = ble_nus_data_send(&m_nus, pTxCtl->pTxBuf + pTxCtl->txDataCount, &usLen,
                                g_stRt.hBleConn, pTxCtl->tx_handler);
      if (uiRet == NRF_SUCCESS) {
        pTxCtl->txDataSize -= g_stRt.bleMaxMtu;
        pTxCtl->txDataCount += g_stRt.bleMaxMtu;
      } else {
        LOGE("TX ERROR\r\n");
      }
    }

    if (uiRet != NRF_SUCCESS && uiRet != NRF_ERROR_RESOURCES) {
      break;
    }
  } while (uiRet == NRF_SUCCESS);

  return uiRet;
}

void nus_clear_tx_flag(void) {
  for (int i = 0; i < NUS_TX_QUEUE; i++) {
    if (astNusTxCtl[i].txDataSize == 0 && astNusTxCtl[i].useCount > 0) {
      astNusTxCtl[i].useCount--;
    }
  }
}

int nus_find_idle(void) {
  for (int i = 0; i < NUS_TX_QUEUE; i++) {
    if (astNusTxCtl[i].useCount == 0) {
      return i;
    }
  }

  return -1;
}

void nus_tx_proc(void) {
  for (int i = 0; i < NUS_TX_QUEUE; i++) {
    if (astNusTxCtl[i].txDataSize) {
      ble_nus_tx_data(&astNusTxCtl[i]);
    }
  }
}

static void nus_data_handler(ble_nus_evt_t* p_evt) {
  if (p_evt->type == BLE_NUS_EVT_RX_DATA) {
    app_periph_proto_pkg(BTM_PERIPH_TRANS, (uint8_t*)p_evt->params.rx_data.p_data,
                         p_evt->params.rx_data.length);  // 串口打印
    log_hexdump("RX2APP", 16, (uint8_t*)p_evt->params.rx_data.p_data,
                p_evt->params.rx_data.length);
    nus_rx_pack_proc((uint8_t*)p_evt->params.rx_data.p_data,
                     p_evt->params.rx_data.length);
  } else if (p_evt->type == BLE_NUS_EVT_TX_RDY) {
    nus_clear_tx_flag();
    nus_tx_proc();
  } else if (p_evt->type == BLE_NUS_EVT_COMM_STARTED) {
    if (p_evt->p_evt_write->handle == p_evt->p_nus->tx_handles.cccd_handle) {
      stDataNotify.bNotifyed = true;
      app_periph_proto_pkg(BLE_NUS_EVT_COMM_STARTED,
                           (uint8_t*)p_evt->params.rx_data.p_data,
                           p_evt->params.rx_data.length);  // 串口打印
      LOGD("Notify DATA START\r\n");
    }
  } else if (p_evt->type == BLE_NUS_EVT_COMM_STOPPED) {
    if (p_evt->p_evt_write->handle == p_evt->p_nus->tx_handles.cccd_handle) {
      stDataNotify.bNotifyed = false;
      LOGD("Notify DATA STOP\r\n");
      // app_stop_emg_timer();
      // app_stop_lsm_timer();
    }
  } else if (p_evt->type == BLE_NUS_EVT_CONNECTED) {
    memset((char*)astNusTxCtl, 0x0, sizeof(tx_ctl_t) * NUS_TX_QUEUE);
  }
  // else if (p_evt->type == BLE_NUS_FALG_START)
  // 自定义BLE_NUS_FALG_START,用于开启外设定时器。
  // {
  //   LOGI("emg_all start !");
  // }
}

void app_nus_state_clear(void) {
  stDataNotify.bNotifyed = false;
  LOGD("Notify DATA STOP\r\n");
}

void app_nus_service_init(void) {
  ble_nus_init_t nus_init;
  ret_code_t     err_code;

  memset(&nus_init, 0, sizeof(nus_init));
  nus_init.data_handler = nus_data_handler;  // 处理接收到的数据而调用的事件处理程序
  err_code              = ble_nus_init(&m_nus, &nus_init);
  APP_ERROR_CHECK(err_code);

  stDataNotify.tx_handler = m_nus.tx_handles.value_handle;
  stDataNotify.txDataSize = 0;
}

void app_nus_start_tx(uint16_t tx_handler, uint8_t* pData, uint16_t length) {
  int i = nus_find_idle();

  if (i >= 0) {
    memcpy(aucNusTxBuf[i], pData, length);
    astNusTxCtl[i].tx_handler  = tx_handler;
    astNusTxCtl[i].pTxBuf      = aucNusTxBuf[i];
    astNusTxCtl[i].txDataSize  = length;
    astNusTxCtl[i].txDataCount = 0;
    astNusTxCtl[i].useCount    = 1;

    ble_nus_tx_data(&astNusTxCtl[i]);
  }
}

void app_nus_data_send(uint8_t* pData, uint16_t length) {
  // log_hexdump("TX2APP", 16, pData, length); // 临时禁用发送数据转储以便查看调试输出
  // LOGD("NUS_DATA\r\n");
  if (g_stRt.hBleConn != BLE_CONN_HANDLE_INVALID && stDataNotify.bNotifyed) {
    app_nus_start_tx(stDataNotify.tx_handler, pData, length);
  }
}
