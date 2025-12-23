#include "main.h"
#include "ble_d.h"
#include "app_protocol.h"
#include "app_utils.h"
#include "ble_nus.h"
#include "app_function.h"
#include "app_device_state.h"

#define APP_BLE_CONN_CFG_TAG 1  // BLE连接配置标签

/** Manufacturer Name String. */
#define BLE_DIS_MANUFACTURER_NAME "Hesi"
#define BLE_DIS_MODEL_NUMBER      "BW02"       /**< Model Number String. */
#define BLE_DIS_SERIAL_NUMBER     "T0139836"   /**< Serial Number String. */
#define BLE_DIS_HW_REVISION       "A1"         /**< Hardware Revision String. */
#define BLE_DIS_FW_REVISION       "1.0.01"     /**< Firmware Revision String. */
#define BLE_DIS_SW_REVISION       "1.0.01"     /**< Software Revision String. */
#define BLE_DIS_MANUFACTURER_ID   0x0000000059 /**< Manufacturer ID for System ID. */
#define BLE_DIS_OU_ID             0x123456 /**< Organizationally unique ID for System ID. */

#define SLV_MIN_CONN_INTERVAL (uint16_t)MSEC_TO_UNITS(8, UNIT_1_25_MS)
#define SLV_MAX_CONN_INTERVAL (uint16_t)MSEC_TO_UNITS(50, UNIT_1_25_MS)
#define SLV_SUPER_TIMEOUT     (uint16_t)MSEC_TO_UNITS(30000, UNIT_10_MS)
#define SLV_BLE_SLAVE_LATENCY 1

/* �㲥����ʱ�䣨180�룩����λΪ10���롣 */
#define APP_ADV_DURATION 18000

BLE_ADVERTISING_DEF(m_advertising); /**< �㲥ģ��ʵ����. */
NRF_BLE_QWR_DEF(m_qwr);             /**< Queuedдģ��������ġ�.*/
NRF_BLE_GATT_DEF(m_gatt);           /**< GATTģ��ʵ����. */

// 设备工作状态全局变量 - 在app_device_state.h中定义

/**@brief �������ڴ����������Ӳ���ģ��Ĵ���
 *
 * @param[in] nrf_error  Error code that contains information about what went wrong.
 */
static void conn_params_error_handler(uint32_t nrf_error) {
  APP_ERROR_HANDLER(nrf_error);
}

uint32_t app_ble_start_adv() {
  LOGI("app_ble_start_adv\r\n");
  return ble_advertising_start(&m_advertising, BLE_ADV_MODE_FAST);
}

/**@brief �����㲥�¼��ĺ�����
 *
 * @param[in] ble_adv_evt  Advertising event.
 */
void on_adv_evt(ble_adv_evt_t ble_adv_evt) {
  switch (ble_adv_evt) {
  case BLE_ADV_EVT_FAST:
    LOGD("Fast Adverstising Start.\r\n");
    // bsp_board_led_on(PERIPHERAL_ADVERTISING_LED);
    break;

  case BLE_ADV_EVT_IDLE: {
    LOGD("Adverstising idle.\r\n");
    ret_code_t err_code = app_ble_start_adv();
    APP_ERROR_CHECK(err_code);
  } break;

  default:
    // No implementation needed.
    break;
  }
}

/**@brief ���ڴ����漰�豸Ӧ�ó����BLE��ջ�¼���
 * �������ڱ�����ΧӦ�ó���״̬��led��
 *
 * @param[in] p_ble_evt  Bluetooth stack event.
 */
void on_ble_peripheral_evt(ble_evt_t const* p_ble_evt) {
  ret_code_t err_code;

  switch (p_ble_evt->header.evt_id) {
  case BLE_GAP_EVT_CONNECTED:  // BLE�����¼�
    LOGI("PERIPHERAL: Connected, handle %d.\r\n", p_ble_evt->evt.gap_evt.conn_handle);
#if 1
    ble_gap_phys_t const phys = {
      .rx_phys = BLE_GAP_PHY_AUTO,
      .tx_phys = BLE_GAP_PHY_AUTO,
    };
    err_code = sd_ble_gap_phy_update(p_ble_evt->evt.gap_evt.conn_handle, &phys);
    APP_ERROR_CHECK(err_code);
    LOGD("PHY update request.\r\n");
#endif

    g_stRt.hBleConn = p_ble_evt->evt.gap_evt.conn_handle;
    err_code        = nrf_ble_qwr_conn_handle_assign(
      &m_qwr, g_stRt.hBleConn);  // �����Ӿ�������Queued Writesģ��
    sd_ble_gap_tx_power_set(BLE_GAP_TX_POWER_ROLE_CONN, g_stRt.hBleConn,
                            TX_POWER_LEVEL);  // ���������㲥�ķ��书�ʡ�
    LOGD("CONN :0X%x\r\n", g_stRt.hBleConn);
    APP_ERROR_CHECK(err_code);
    app_ble_perph_conn_state(true);  // ����ָʾ״̬����

    // 尝试恢复之前保存的工作状态
    LOGI("Attempting to restore previous device state...\r\n");
    app_device_state_restore();

    break;

  case BLE_GAP_EVT_DISCONNECTED:  // BLEδ�����¼�
    LOGI("PERIPHERAL: Disconnected, handle %d, reason 0x%x.\r\n",
         p_ble_evt->evt.gap_evt.conn_handle,
         p_ble_evt->evt.gap_evt.params.disconnected.reason);

    // 保存当前工作状态
    LOGI("Saving device state before disconnect...\r\n");
    // 保持肌电数据采集状态
    // 保存通知状态
    g_device_state.notification_enabled = stDataNotify.bNotifyed;

    // 保存工作状态到非易失性存储
    app_device_state_save();

    g_stRt.bleMaxMtu = 0;
    g_stRt.hBleConn  = BLE_CONN_HANDLE_INVALID;
    app_nus_state_clear();
    app_ble_perph_conn_state(false);  // ָʾ����
    break;

  case BLE_GAP_EVT_PHY_UPDATE_REQUEST: {  // PHY��������
    LOGD("PHY update request.\r\n");
    ble_gap_phys_t const phys = {
      .rx_phys = BLE_GAP_PHY_AUTO,
      .tx_phys = BLE_GAP_PHY_AUTO,
    };
    err_code = sd_ble_gap_phy_update(p_ble_evt->evt.gap_evt.conn_handle, &phys);
    APP_ERROR_CHECK(err_code);
  } break;

  case BLE_GATTC_EVT_TIMEOUT:  // �ͻ��˳�ʱ����
    LOGD("PERIPHERAL: GATT Client Time-out.\r\n");
    err_code =
      sd_ble_gap_disconnect(p_ble_evt->evt.gattc_evt.conn_handle,
                            BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);  // �����Ͽ�����
    APP_ERROR_CHECK(err_code);
    break;

  case BLE_GATTS_EVT_TIMEOUT:  // �豸�˳�ʱ����
    LOGD("PERIPHERAL: GATT Server Time-out.\r\n");
    err_code =
      sd_ble_gap_disconnect(p_ble_evt->evt.gatts_evt.conn_handle,
                            BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);  // �����Ͽ�����
    APP_ERROR_CHECK(err_code);
    break;

  case BLE_EVT_USER_MEM_REQUEST:
    err_code = sd_ble_user_mem_reply(p_ble_evt->evt.gap_evt.conn_handle,
                                     NULL);  // �����û��ڴ�����Ļظ�
    APP_ERROR_CHECK(err_code);
    break;

  case BLE_GATTS_EVT_RW_AUTHORIZE_REQUEST: {  // ��д��Ȩ����
    ble_gatts_evt_rw_authorize_request_t  req;
    ble_gatts_rw_authorize_reply_params_t auth_reply;

    req = p_ble_evt->evt.gatts_evt.params.authorize_request;

    if (req.type != BLE_GATTS_AUTHORIZE_TYPE_INVALID) {
      if ((req.request.write.op == BLE_GATTS_OP_PREP_WRITE_REQ)
          || (req.request.write.op == BLE_GATTS_OP_EXEC_WRITE_REQ_NOW)
          || (req.request.write.op == BLE_GATTS_OP_EXEC_WRITE_REQ_CANCEL)) {
        if (req.type == BLE_GATTS_AUTHORIZE_TYPE_WRITE) {
          auth_reply.type = BLE_GATTS_AUTHORIZE_TYPE_WRITE;
        } else {
          auth_reply.type = BLE_GATTS_AUTHORIZE_TYPE_READ;
        }

        auth_reply.params.write.gatt_status = APP_FEATURE_NOT_SUPPORTED;
        err_code = sd_ble_gatts_rw_authorize_reply(p_ble_evt->evt.gatts_evt.conn_handle,
                                                   &auth_reply);  // ��Ȩ��д����
        APP_ERROR_CHECK(err_code);
      }
    }
  } break;  // BLE_GATTS_EVT_RW_AUTHORIZE_REQUEST

  case BLE_GAP_EVT_PHY_UPDATE: {  // PHY���³�������ɡ�
                                  // (PHY���������ߵ��źŵĴ���ͽ���)
    ble_gap_evt_phy_update_t const* p_phy_evt =
      &p_ble_evt->evt.gap_evt.params.phy_update;

    if (p_phy_evt->status == BLE_HCI_STATUS_CODE_LMP_ERROR_TRANSACTION_COLLISION) {
      // Ignore LL collisions.
      LOGI("LL transaction collision during PHY update.\r\n");
      break;
    }

    ble_gap_phys_t phys = { 0 };
    phys.tx_phys        = p_phy_evt->tx_phy;
    phys.rx_phys        = p_phy_evt->rx_phy;

    LOGI("PHY update %s. PHY set to %s.\r\n",
         (p_phy_evt->status == BLE_HCI_STATUS_CODE_SUCCESS) ? "accepted" : "rejected",
         ut_phy_str(&phys));
  } break;

  case BLE_GAP_EVT_AUTH_KEY_REQUEST:
    LOGD("BLE_GAP_EVT_AUTH_KEY_REQUEST\r\n");
    err_code = sd_ble_gap_auth_key_reply(p_ble_evt->evt.gap_evt.conn_handle,
                                         BLE_GAP_AUTH_KEY_TYPE_PASSKEY,
                                         (uint8_t*)STATIC_PASSKEY);
    APP_ERROR_CHECK(err_code);
    LOGI("使用静态PIN码 '001234' 响应认证请求\r\n");
    break;

  default:
    // No implementation needed.
    break;
  }
}

/**@brief   �������Ӳ���ģ��ĺ�����
 *
 * @details �ú����������ݸ�Ӧ�ó�������Ӳ���ģ���е������¼����á�
 * @note
 * ������������þ��ǶϿ����ӡ������ͨ���򵥵�����disconnect_on_fail���ò�������ɣ�
 * ��������ʹ���¼����������������ʾ�����÷���
 * @param[in] p_evt  �����Ӳ���ģ���յ����¼���
 */
void on_conn_params_evt(ble_conn_params_evt_t* p_evt) {
  ret_code_t err_code;
  uint16_t   conn_handle = p_evt->conn_handle;

  if (p_evt->evt_type == BLE_CONN_PARAMS_EVT_FAILED) {
    err_code = sd_ble_gap_disconnect(conn_handle, BLE_HCI_CONN_INTERVAL_UNACCEPTABLE);
    APP_ERROR_CHECK(err_code);
  }
}

/**@brief ��ʼ�����Ӳ���ģ��ĺ�����
 */
void conn_params_init(void) {
  ret_code_t             err_code;
  ble_conn_params_init_t cp_init;

  memset(&cp_init, 0, sizeof(cp_init));

  cp_init.p_conn_params                  = NULL;
  cp_init.first_conn_params_update_delay = FIRST_CONN_PARAMS_UPDATE_DELAY;
  cp_init.next_conn_params_update_delay  = NEXT_CONN_PARAMS_UPDATE_DELAY;
  cp_init.max_conn_params_update_count   = MAX_CONN_PARAMS_UPDATE_COUNT;
  cp_init.start_on_notify_cccd_handle    = BLE_CONN_HANDLE_INVALID;
  cp_init.disconnect_on_fail             = true;
  cp_init.evt_handler                    = on_conn_params_evt;
  cp_init.error_handler                  = conn_params_error_handler;

  err_code = ble_conn_params_init(&cp_init);
  APP_ERROR_CHECK(err_code);
}

ble_opt_t m_static_pin_option;

/**@brief ��ʼ��GAP�ĺ�����
 *
 * @details �ú��������豸���б����GAP ��Generic Access
 * Profile�������������豸���ơ���ۺ���ѡ���Ӳ�����
 *
 */
void gap_params_init(void) {
  uint32_t                err_code;
  ble_gap_conn_params_t   gap_conn_params;
  ble_gap_conn_sec_mode_t sec_mode;

  BLE_GAP_CONN_SEC_MODE_SET_OPEN(&sec_mode);

  err_code = sd_ble_gap_device_name_set(&sec_mode, (const uint8_t*)g_stSysConf.ble_name,
                                        strlen(g_stSysConf.ble_name));  // gap����
  APP_ERROR_CHECK(err_code);

  err_code = sd_ble_gap_appearance_set(BLE_APPEARANCE_GENERIC_GLUCOSE_METER);  // ���
  APP_ERROR_CHECK(err_code);

  memset(&gap_conn_params, 0, sizeof(gap_conn_params));

  gap_conn_params.min_conn_interval = SLV_MIN_CONN_INTERVAL;
  gap_conn_params.max_conn_interval = SLV_MAX_CONN_INTERVAL;
  gap_conn_params.slave_latency     = SLV_BLE_SLAVE_LATENCY;
  gap_conn_params.conn_sup_timeout  = SLV_SUPER_TIMEOUT;

  err_code = sd_ble_gap_ppcp_set(&gap_conn_params);  // gsp��ѡ���Ӳ���
  APP_ERROR_CHECK(err_code);

  // ��������Կ�׵Ĵ����
  // 设置静态密钥值的代码
  uint8_t passkey[]                             = STATIC_PASSKEY;
  m_static_pin_option.gap_opt.passkey.p_passkey = passkey;
  err_code = sd_ble_opt_set(BLE_GAP_OPT_PASSKEY, &m_static_pin_option);
  APP_ERROR_CHECK(err_code);
  LOGI("已设置静态PIN码为 '001234'\r\n");
}

/**@brief UUIDs that the central application scans for if the name above is set to an
 * empty string, and that are to be advertised by the peripherals.
 */
static ble_uuid_t m_adv_uuids[] = {
  { BLE_UUID_NUS_SERVICE, BLE_UUID_TYPE_BLE }  //  0x180A      ,0X01
};

/**@brief �����Ŷ�дģ�����ĺ�����
 *
 * @details ָ��ú�����ָ�뽫���ݸ�ÿ��������Ҫ֪ͨӦ�ó����йش���ķ���
 *
 * @param[in]   nrf_error   ����������Ϣ�Ĵ�����롣
 */
void nrf_qwr_error_handler(uint32_t nrf_error) {
  // APP_ERROR_HANDLER(nrf_error);
  LOGE("QWR ERR:0x%08x\r\n", nrf_error);
}

static void advertising_config_get(ble_adv_modes_config_t* p_config) {
  memset(p_config, 0, sizeof(ble_adv_modes_config_t));

  p_config->ble_adv_fast_enabled  = true;
  p_config->ble_adv_fast_interval = ADV_INTERVAL;  // 320*0.625 = 200ms
  p_config->ble_adv_fast_timeout  = APP_ADV_DURATION;
}

/**
 *	@brief	 �����Ͽ��������豸
 *	@details
 *
 *	@param		conn_handle ���Ӿ��
 *	@param		p_context   ����
 *	@retval		void
 */
void disconnect_ble(uint16_t conn_handle, void* p_context) {
  UNUSED_PARAMETER(p_context);

  ret_code_t err_code =
    sd_ble_gap_disconnect(conn_handle, BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);
  if (err_code != NRF_SUCCESS) {
    LOGW("Failed to disconnect_ble. Handle: %d Error: %d\r\n", conn_handle, err_code);
  } else {
    LOGD("Disconnected. Handle %d\r\n", conn_handle);
  }
}

/**
 *	@brief		DFU�¼��ص�
 *	@details  ��������ڸ���DFU�¼�����ѡ���������ִ���κβ���������´˴���
 *
 *	@param		event �¼����ް�ť��ȫDFU����
 *	@retval		void
 */
void ble_dfu_evt_handler(ble_dfu_buttonless_evt_type_t event) {
  switch (event) {
  case BLE_DFU_EVT_BOOTLOADER_ENTER_PREPARE: {
    LOGD("Preparing to enter bootloader mode.\r\n");

    // ��ֹ�豸����ڶϿ����ӡ�
    ble_adv_modes_config_t config;
    advertising_config_get(&config);
    config.ble_adv_on_disconnect_disabled = true;
    ble_advertising_modes_config_set(&m_advertising, &config);

    // �Ͽ���ǰ���ӵ������������豸��
    // ���ǽ��շ������ָʾ�������
    // ���豸�̼����³ɹ�������ֹ����������
    uint32_t conn_count = ble_conn_state_for_each_connected(disconnect_ble, NULL);
    LOGD("Disconnected %d links.\r\n", conn_count);
    UNUSED_VARIABLE(conn_count);
    break;
  }

  case BLE_DFU_EVT_BOOTLOADER_ENTER:
    LOGD("Device will enter bootloader mode.\r\n");
    break;

  case BLE_DFU_EVT_BOOTLOADER_ENTER_FAILED:
    LOGE("Request to enter bootloader mode failed asynchroneously.\r\n");
    break;

  case BLE_DFU_EVT_RESPONSE_SEND_ERROR:
    LOGE("Request to send a response to client failed.\r\n");
    APP_ERROR_CHECK(false);
    break;

  default:
    LOGE("Unknown event from ble_dfu_buttonless.\r\n");
    break;
  }
}

/**
 *	@brief		���������ʼ��
 *	@details
 *
 *	@param
 *	@retval		void
 */
static void services_init(void) {
  uint32_t                  err_code;
  nrf_ble_qwr_init_t        qwr_init  = { 0 };
  ble_dfu_buttonless_init_t dfus_init = { 0 };

  // ��ʼ������дģ�顣
  qwr_init.error_handler = nrf_qwr_error_handler;
  err_code = nrf_ble_qwr_init(&m_qwr, &qwr_init);  // ����дģ���Ǵ���BLEͨ���е����ݴ���ʹ洢
  APP_ERROR_CHECK(err_code);
  // ��ʼ��DFU
  // ���첽SVCI�ӿڳ�ʼ��Ϊ�������س���
  // APP_ERROR_CHECK(ble_dfu_buttonless_async_svci_init());
  err_code = ble_dfu_buttonless_async_svci_init();  // SVCL���ڱ�ʶ�豸�ṩ�ķ������ͣ�
  // ���������豸�˽���豸�Ĺ��ܺͿ��õ����ݽ�����ʽ
  LOGD("ble_dfu_buttonless_async_svci_init RET:0x%08x\r\n",
       err_code);  // ����ֵΪ0x00000004��ͨ����ʾ���ʳ�ͻ

  dfus_init.evt_handler = ble_dfu_evt_handler;
  err_code              = ble_dfu_buttonless_init(&dfus_init);
  APP_ERROR_CHECK(err_code);

  app_nus_service_init();  // nus��ʼ��
  // bluetooth_init();
}

/**@brief ��ʼ���㲥���ܵĺ����� */
void advertising_init(void) {
  ret_code_t             err_code;
  ble_advertising_init_t init;

  memset(&init, 0, sizeof(init));

  services_init();  // �����ʼ��

  init.advdata.name_type          = BLE_ADVDATA_FULL_NAME;           // �豸����
  init.advdata.include_appearance = true;                            // �Ƿ�������
  init.advdata.flags = BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE;  // һ��ɷ���ģʽ
  init.advdata.uuids_complete.uuid_cnt = sizeof(m_adv_uuids) / sizeof(m_adv_uuids[0]);
  init.advdata.uuids_complete.p_uuids  = m_adv_uuids;  // 0Xfff0��01

  init.config.ble_adv_fast_enabled  = true;              // ���ٹ㲥
  init.config.ble_adv_fast_interval = ADV_INTERVAL;      // �㲥���
  init.config.ble_adv_fast_timeout  = APP_ADV_DURATION;  // �㲥����ʱ��
  init.evt_handler                  = on_adv_evt;        // �㲥�¼��ص�

  sd_ble_gap_tx_power_set(BLE_GAP_TX_POWER_ROLE_ADV, m_advertising.adv_handle,
                          TX_POWER_LEVEL);  // ���÷��书��

  err_code = ble_advertising_init(&m_advertising, &init);  // ���ù㲥����
  APP_ERROR_CHECK(err_code);

  ble_advertising_conn_cfg_tag_set(&m_advertising,
                                   APP_BLE_CONN_CFG_TAG);  // �㲥���Ӳ�������
}

/************************************************************************************
 *	@brief		GATT���¼�����
 *	@details
 *
 *	@param		p_gatt GATTָ��
 *	@param		p_evt  GATT�¼�ָ��
 *	@retval		void
 ***********************************************************************************/
void gatt_evt_handler(nrf_ble_gatt_t* p_gatt, nrf_ble_gatt_evt_t const* p_evt) {
  uint16_t m_ble_nus_max_data_len;

  switch (p_evt->evt_id) {
  case NRF_BLE_GATT_EVT_ATT_MTU_UPDATED:  // PDU���������������
    m_ble_nus_max_data_len =
      p_evt->params.att_mtu_effective - OPCODE_LENGTH - HANDLE_LENGTH;
    g_stRt.bleMaxMtu = (uint8_t)m_ble_nus_max_data_len;
    LOGD("MTU changed successfully. Data len is set to 0x%X(%d)\r\n",
         m_ble_nus_max_data_len, m_ble_nus_max_data_len);
    // �����豸�����ݴ���������ܹ����յ�������ݰ���С
    break;

  case NRF_BLE_GATT_EVT_DATA_LENGTH_UPDATED:
    LOGD("updated\r\n");
    break;

  default:
    break;
  }

  LOGD("ATT MTU exchange completed. central 0x%x peripheral 0x%x\r\n",
       p_gatt->att_mtu_desired_central, p_gatt->att_mtu_desired_periph);
}

/************************************************************************************
 *	@brief		GATTģ���ʼ��
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void gatt_init(void) {
  ret_code_t err_code = nrf_ble_gatt_init(&m_gatt, gatt_evt_handler);
  APP_ERROR_CHECK(err_code);

  err_code = nrf_ble_gatt_att_mtu_periph_set(&m_gatt, NRF_SDH_BLE_GATT_MAX_MTU_SIZE);
  APP_ERROR_CHECK(err_code);
}
