/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-12-05 14:18:59
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-12-25 10:27:45
 */
#include "app_emg.h"

/**@brief LED Button client initialization.
 */
static void lbs_c_init(void) {
  ret_code_t       err_code;
  ble_lbs_c_init_t lbs_c_init_obj;

  lbs_c_init_obj.evt_handler = lbs_c_evt_handler;

  err_code = ble_lbs_c_init(&m_ble_lbs_c, &lbs_c_init_obj);
  APP_ERROR_CHECK(err_code);
}

//******************************************************************
// fn : ble_evt_handler
//
// brief : BLE事件回调
// details : 包含以下几种事件类型：COMMON、GAP、GATT Client、GATT Server、L2CAP
//
// param : ble_evt_t  事件类型
//         p_context  未使用
//
// return : none
static void ble_evt_handler(ble_evt_t const* p_ble_evt, void* p_context) {
  ret_code_t                     err_code;
  ble_gap_evt_t const*           p_gap_evt       = &p_ble_evt->evt.gap_evt;
  ble_gap_evt_connected_t const* p_connected_evt = &p_gap_evt->params.connected;

  switch (p_ble_evt->header.evt_id) {
  // 连接
  case BLE_GAP_EVT_CONNECTED:
    NRF_LOG_INFO("Connected. conn_DevAddr: %s\nConnected. conn_handle: "
                 "0x%04x\nConnected. conn_Param: %d,%d,%d,%d",
                 Util_convertBdAddr2Str((uint8_t*)p_connected_evt->peer_addr.addr),
                 p_gap_evt->conn_handle, p_connected_evt->conn_params.min_conn_interval,
                 p_connected_evt->conn_params.max_conn_interval,
                 p_connected_evt->conn_params.slave_latency,
                 p_connected_evt->conn_params.conn_sup_timeout);
    m_conn_handle = p_gap_evt->conn_handle;

    err_code = ble_led_c_handles_assign(&m_ble_led_c, m_conn_handle, NULL);
    APP_ERROR_CHECK(err_code);

    // 开始发现服务，NUS客户端等待发现结果
    err_code = ble_db_discovery_start(&m_db_disc, p_ble_evt->evt.gap_evt.conn_handle);
    APP_ERROR_CHECK(err_code);
    break;
  }
}

//******************************************************************************
// fn :ble_led_c_on_db_disc_evt
//
// brief : 处理led服务发现的函数
//
// param : p_ble_led_c -> 指向LED客户端结构的指针
//         p_evt -> 指向从数据库发现模块接收到的事件的指针
//
// return : none
void ble_led_c_on_db_disc_evt(ble_led_c_t*                  p_ble_led_c,
                              ble_db_discovery_evt_t const* p_evt) {
  // 判断LED服务是否发现完成
  if (p_evt->evt_type == BLE_DB_DISCOVERY_COMPLETE
      && p_evt->params.discovered_db.srv_uuid.uuid == LED_UUID_SERVICE
      && p_evt->params.discovered_db.srv_uuid.type == p_ble_led_c->uuid_type) {
    ble_led_c_evt_t evt;

    evt.evt_type    = BLE_LED_C_EVT_DISCOVERY_COMPLETE;
    evt.conn_handle = p_evt->conn_handle;

    for (uint32_t i = 0; i < p_evt->params.discovered_db.char_count; i++) {
      const ble_gatt_db_char_t* p_char =
        &(p_evt->params.discovered_db.charateristics[i]);
      switch (p_char->characteristic.uuid.uuid) {
      // 根据LED特征值的UUID，获取我们句柄handle_value
      case LED_UUID_CHAR:
        evt.params.peer_db.led_handle = p_char->characteristic.handle_value;
        break;

      default:
        break;
      }
    }

    NRF_LOG_DEBUG("Led Button Service discovered at peer.");

    // 如果实例是在db_discovery之前分配的，则分配db_handles
    if (p_ble_led_c->conn_handle != BLE_CONN_HANDLE_INVALID) {
      if (p_ble_led_c->peer_led_db.led_handle == BLE_GATT_HANDLE_INVALID) {
        p_ble_led_c->peer_led_db = evt.params.peer_db;
      }
    }

    p_ble_led_c->evt_handler(p_ble_led_c, &evt);
  }
}

//******************************************************************
// fn : db_disc_handler
//
// brief : 用于处理数据库发现事件的函数
// details : 此函数是一个回调函数，用于处理来自数据库发现模块的事件。
//           根据发现的UUID，此功能将事件转发到各自的服务。
//
// param : p_event -> 指向数据库发现事件的指针
//
// return : none
static void db_disc_handler(ble_db_discovery_evt_t* p_evt) {
  ble_led_c_on_db_disc_evt(&m_ble_led_c, p_evt);
}
/**@brief Handles events coming from the LED Button central module.
 */
static void lbs_c_evt_handler(ble_lbs_c_t* p_lbs_c, ble_lbs_c_evt_t* p_lbs_c_evt) {
  switch (p_lbs_c_evt->evt_type) {
  case BLE_LBS_C_EVT_DISCOVERY_COMPLETE: {
    ret_code_t err_code;

    err_code = ble_lbs_c_handles_assign(&m_ble_lbs_c, p_lbs_c_evt->conn_handle,
                                        &p_lbs_c_evt->params.peer_db);
    NRF_LOG_INFO("LED Button service discovered on conn_handle 0x%x.",
                 p_lbs_c_evt->conn_handle);

    err_code = app_button_enable();
    APP_ERROR_CHECK(err_code);

    // LED Button service discovered. Enable notification of Button.
    err_code = ble_lbs_c_button_notif_enable(p_lbs_c);
    APP_ERROR_CHECK(err_code);
  } break;  // BLE_LBS_C_EVT_DISCOVERY_COMPLETE

  case BLE_LBS_C_EVT_BUTTON_NOTIFICATION: {
    NRF_LOG_INFO("Button state changed on peer to 0x%x.",
                 p_lbs_c_evt->params.button.button_state);
    if (p_lbs_c_evt->params.button.button_state) {
      bsp_board_led_on(LEDBUTTON_LED);
    } else {
      bsp_board_led_off(LEDBUTTON_LED);
    }
  } break;  // BLE_LBS_C_EVT_BUTTON_NOTIFICATION

  default:
    // No implementation needed.
    break;
  }
}

//******************************************************************
// fn : ble_led_c_evt_handler
//
// brief : LED服务事件
//
// param : none
//
// return : none
static void ble_led_c_evt_handler(ble_led_c_t* p_ble_led_c, ble_led_c_evt_t* p_evt) {
  ret_code_t err_code;

  switch (p_evt->evt_type) {
  case BLE_LED_C_EVT_DISCOVERY_COMPLETE:
    NRF_LOG_INFO("Discovery complete.");
    err_code = ble_led_c_handles_assign(&m_ble_led_c, p_evt->conn_handle,
                                        &p_evt->params.peer_db);
    APP_ERROR_CHECK(err_code);
    break;
  default:
    break;
  }
}

uint32_t ble_lbs_c_init(ble_lbs_c_t* p_ble_lbs_c, ble_lbs_c_init_t* p_ble_lbs_c_init) {
  uint32_t      err_code;
  ble_uuid_t    lbs_uuid;
  ble_uuid128_t lbs_base_uuid = { LBS_UUID_BASE };  // 基础UUID

  VERIFY_PARAM_NOT_NULL(p_ble_lbs_c);
  VERIFY_PARAM_NOT_NULL(p_ble_lbs_c_init);
  VERIFY_PARAM_NOT_NULL(p_ble_lbs_c_init->evt_handler);

  p_ble_lbs_c->peer_lbs_db.button_cccd_handle = BLE_GATT_HANDLE_INVALID;
  p_ble_lbs_c->peer_lbs_db.button_handle      = BLE_GATT_HANDLE_INVALID;
  p_ble_lbs_c->peer_lbs_db.led_handle         = BLE_GATT_HANDLE_INVALID;
  p_ble_lbs_c->conn_handle = BLE_CONN_HANDLE_INVALID;        // 清空连接句柄
  p_ble_lbs_c->evt_handler = p_ble_lbs_c_init->evt_handler;  // 分配事件
  // 添加基础UUID
  err_code = sd_ble_uuid_vs_add(&lbs_base_uuid, &p_ble_lbs_c->uuid_type);
  if (err_code != NRF_SUCCESS) {
    return err_code;
  }
  VERIFY_SUCCESS(err_code);

  lbs_uuid.type = p_ble_lbs_c->uuid_type;  // 主服务UUID类型
  lbs_uuid.uuid = LBS_UUID_SERVICE;        // 主服务UUID
  // 用于注册DB发现模块的函数
  return ble_db_discovery_evt_register(&lbs_uuid);
}

/**@brief Database discovery initialization.
 */
static void db_discovery_init(void) {
  ret_code_t err_code = ble_db_discovery_init(db_disc_handler);
  APP_ERROR_CHECK(err_code);
}

/**@brief Function for handling database discovery events.
 *
 * @details This function is callback function to handle events from the database
 * discovery module. Depending on the UUIDs that are discovered, this function should
 * forward the events to their respective services.
 *
 * @param[in] p_event  Pointer to the database discovery event.
 */
static void db_disc_handler(ble_db_discovery_evt_t* p_evt) {
  ble_lbs_on_db_disc_evt(&m_ble_lbs_c, p_evt);
}

void ble_lbs_on_db_disc_evt(ble_lbs_c_t*                  p_ble_lbs_c,
                            ble_db_discovery_evt_t const* p_evt) {
  // Check if the Led Button Service was discovered.
  if (p_evt->evt_type == BLE_DB_DISCOVERY_COMPLETE
      && p_evt->params.discovered_db.srv_uuid.uuid == LBS_UUID_SERVICE
      && p_evt->params.discovered_db.srv_uuid.type == p_ble_lbs_c->uuid_type) {
    ble_lbs_c_evt_t evt;

    evt.evt_type    = BLE_LBS_C_EVT_DISCOVERY_COMPLETE;
    evt.conn_handle = p_evt->conn_handle;

    for (uint32_t i = 0; i < p_evt->params.discovered_db.char_count; i++) {
      const ble_gatt_db_char_t* p_char =
        &(p_evt->params.discovered_db.charateristics[i]);
      switch (p_char->characteristic.uuid.uuid) {
      case LBS_UUID_LED_CHAR:
        evt.params.peer_db.led_handle = p_char->characteristic.handle_value;
        break;
      case LBS_UUID_BUTTON_CHAR:
        evt.params.peer_db.button_handle      = p_char->characteristic.handle_value;
        evt.params.peer_db.button_cccd_handle = p_char->cccd_handle;
        break;

      default:
        break;
      }
    }

    NRF_LOG_DEBUG("Led Button Service discovered at peer.");
    // If the instance has been assigned prior to db_discovery, assign the db_handles
    if (p_ble_lbs_c->conn_handle != BLE_CONN_HANDLE_INVALID) {
      if ((p_ble_lbs_c->peer_lbs_db.led_handle == BLE_GATT_HANDLE_INVALID)
          && (p_ble_lbs_c->peer_lbs_db.button_handle == BLE_GATT_HANDLE_INVALID)
          && (p_ble_lbs_c->peer_lbs_db.button_cccd_handle == BLE_GATT_HANDLE_INVALID)) {
        p_ble_lbs_c->peer_lbs_db = evt.params.peer_db;
      }
    }

    p_ble_lbs_c->evt_handler(p_ble_lbs_c, &evt);
  }
}

// uint32_t m_dfu_service_init(m_dfu_service_t *p_dfu,const ble_dfu_init_t * p_dfu_init)
// {
//     uint32_t      err_code;
//     ble_uuid_t    ble_uuid;
//     ble_add_char_params_t  add_char_params;

//     //Initialaze service structure.
//     p_dfu->rx_data_handler = p_dfu_init->rx_data_handler;

//     //Add service
//     ble_uuid128_t base_uuid = BASE_SERVICE_UUID;
//     err_code = sd_ble_gatts_service_add(&base_uuid,
//                                         &p_dfu->uuid_type);  // 添加服务
//     VERIFY_SUCCESS(err_code);

//     ble_uuid.type = p_dfu->uuid_type;
//     ble_uuid.uuid M_DFU_SERVICE_UUID;

//     err_code =
//     sd_ble_gatts_service_add(BLE_GATTS_SRVC_TYPE_PRIMARY,&ble_uuid,&p_dfu->service_handle);
//     VERIFY_SUCCESS(err_code);
//     // 添加TX特性。
//     memset(&add_char_params, 0, sizeof(add_char_params));
//     add_char_params.uuid                     = M_DFU_SERVICE_UUID_TX;
//     add_char_params.uuid_type                = p_dfu->uuid_type;
//     add_char_params.max_len                  = sizeof(uint8_t);
//     add_char_params.init_len                 = sizeof(uint8_t);
//     add_char_params.char_props.read          = 1;
//     add_char_params.char_props.notify        = 1;

//     add_char_params.read_access  = SEC_OPEN;
//     add_char_params.cccd_write_access = SEC_OPEN;

//     err_code =
//         characteristic_add(p_dfu->service_handle, &add_char_params,
//         &p_nus->tx_handles);
//     if (err_code != NRF_SUCCESS) {
//         return err_code;
//     }

//     // 添加RX特性。
//     memset(&add_char_params, 0, sizeof(add_char_params));
//     add_char_params.uuid                     = M_DFU_SERVICE_UUID_RX;
//     add_char_params.uuid_type                = p_dfu->uuid_type;
//     add_char_params.max_len                  = sizeof(uint8_t);
//     add_char_params.init_len                 = sizeof(uint8_t);
//     add_char_params.char_props.read          = 1;
//     add_char_params.char_props.write        = 1;

//     add_char_params.read_access  = SEC_OPEN;
//     add_char_params.write_access = SEC_OPEN;

//     err_code =
//         characteristic_add(p_dfu->service_handle, &add_char_params,
//         &p_dfu->tx_handles);
//     if (err_code != NRF_SUCCESS) {
//         return err_code;
//     }
// }

// static uint32_t m_notify_char_add(m_dfu_t *p_dfus,uint16_t uuid)
// {
//     ble_gatts_char_md_t char_md;
//     ble_uuid_t  ble_uuid;
//     ble_gatts_attr_t   attr_char_value;
//     ble_gatts_attr_md_t  cccd_md;
//     ble_gatts_attr_md_t  attr_md;

//     memset(&cccd_md, 0 ,sizeof(cccd_md));
//     BLE_GAP_CONN_SEC_MODE_SET
// }