/*ble_1c1p_s v1.01
 * ���ߣ�Mr.dai
 * �ر�����ɨ�趨ʱ��
 * 2024-11-27
 */
#include "main.h"
#include "ble_m.h"
#include "ble_d.h"
#include "pm_m.h"
#include "app_fstorage.h"
#include "app_protocol.h"
#include "ble_srv_common.h"
#include "app_function.h"
#include "board_adc.h"
#include "lsm6ds3tr_c_read_data_polling.h"
#include "lsm6ds3tr-c_reg.h"
#include "IMU.h"
#include "app_device_state.h"
/************************************************************************************
 *     nRF52840 FLASH�ֲ�  1M
 *     -----------------------------------------------------------------
 *     |  Bootloader setting         |  0x000FF000 - 0x00100000(4KB)   |
 *     |  MBR parameter storage      |  0x000FE000 - 0x000FF000(4KB)   |
 *     |  Bootloader                 |  0x000F8000 - 0x000FE000(24KB)  |
 *     |  App area(incl. free apace) |  0x00027000 - 0x000F8000(792KB) |
 *     |  SoftDevice                 |  0x00001000 - 0x00027000(152KB) |
 *     |  Master Boot Record(MBR)    |  0x00000000 - 0x00001000(4KB)   |
 *     -----------------------------------------------------------------
 *
 *     nRF52832 FLASH�ֲ�  512KB
 *     --------------------------------------------------------------------------
 *     |  Bootloader setting         |  0x0007F000 - 0x00080000(4KB)						|
 *     |  MBR parameter storage      |  0x0007E000 - 0x0007F000(4KB)						|
 *     |  Bootloader                 |  0x00078000 - 0x0007E000(24KB)						|
 *     |  FDS				                 |  0x0006F000 - 0x00078000(36KB   0x9000)	|
 *     |  App config								 |  0x0006E000 - 0x0006F000(1KB)						|
 *     |  App area(incl. free apace) |  0x00026000 - 0x0006E000(288KB  0x48000) |
 *     |  SoftDevice                 |  0x00001000 - 0x00026000(152KB)					|
 *     |  Master Boot Record(MBR)    |  0x00000000 - 0x00001000(4KB)						|
 *     --------------------------------------------------------------------------
 ************************************************************************************/

// ˢ��ɨ���豸���ݵĶ�ʱ����
APP_TIMER_DEF(m_scan_manage_timer);  // ����ɨ��
// APP_TIMER_DEF(m_60s_timer);
APP_TIMER_DEF(m_500ms_timer);  // �����㲥
APP_TIMER_DEF(m_100ms_timer);  // ���������̰��ж�
APP_TIMER_DEF(m_lsm_timer);    // ���ݲɼ�
APP_TIMER_DEF(m_emg_timer);    // ���ݲɼ�
// APP_TIMER_DEF(m_nus_send_timer);    // ���ݷ���

__ALIGN(4) app_runtime_t g_stRt       = { 0 };
__ALIGN(4) app_sys_conf_t g_stSysConf = { 0 };

BLE_LBS_DEF(m_lbs);  // ���ù۲���

extern All_flag my_flag;
extern tx_ctl_t stDataNotify;
static uint8_t  num_key = 0;  // ��������
/************************************************************************************
 *	@brief		����ϵͳ������Ϣ
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void            app_sys_conf_save(void) {
  uint8_t* pConf = (uint8_t*)&g_stSysConf;

  // ����CRC32
  g_stSysConf.crc =
    crc32_compute(pConf + 4, sizeof(app_sys_conf_t) - 4,
                             NULL);  // g_stSysConf.scanNameFilter[MAX_SCAN_EXP_LEN];

  app_fs_erase(APP_SYS_CONF_ADDR, 1);
  app_fs_write(APP_SYS_CONF_ADDR, pConf, sizeof(app_sys_conf_t));
}

/************************************************************************************
 *	@brief		����ϵͳ������ϢΪĬ��ֵ
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void app_sys_conf_default(void) {
  memset((char*)&g_stSysConf, 0x0, sizeof(app_sys_conf_t));

  g_stSysConf.conf_ver = APP_SYS_CONF_VER;
  sprintf(g_stSysConf.ble_name, "%s", DEVICE_NAME);

  // ����ɨ�����
  // sprintf((char*)g_stSysConf.scanNameFilter, "%s", "DT|EMG-");  // "PTP|HS3");
  // g_stSysConf.scanEnable = true;      //�����Ƿ�������ɨ��

  app_sys_conf_save();
  nrf_delay_ms(500);
  app_sys_conf_load();
}

/************************************************************************************
 *	@brief		����ϵͳ����
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void app_sys_conf_load(void) {
  uint8_t* pConf = (uint8_t*)&g_stSysConf;
  uint32_t crc   = 0;

  memcpy(pConf, (uint8_t*)APP_SYS_CONF_ADDR, sizeof(app_sys_conf_t));
  // app_fs_read(APP_SYS_CONF_ADDR, pConf, sizeof(app_sys_conf_t));

  crc = crc32_compute(pConf + 4, sizeof(app_sys_conf_t) - 4, NULL);
  if (crc == g_stSysConf.crc && g_stSysConf.conf_ver == APP_SYS_CONF_VER) {
    LOGI("Load system configure...OK\r\n");
    LOGI("[g_stSysConf] ble_name:%s scanNameFilter:%s "
         "bondPrinterMac:%02X:%02X:%02X:%02X:%02X:%02X  SCAN_SW:%d\r\n",
         g_stSysConf.ble_name, g_stSysConf.scanNameFilter,
         g_stSysConf.bondPrinterMac[5], g_stSysConf.bondPrinterMac[4],
         g_stSysConf.bondPrinterMac[3], g_stSysConf.bondPrinterMac[2],
         g_stSysConf.bondPrinterMac[1], g_stSysConf.bondPrinterMac[0],
         g_stSysConf.scanEnable);
  } else {
    LOGE("Load system configure error. reset to default\r\n");
    app_sys_conf_default();
  }

  if ((uint8_t)g_stSysConf.ble_name[0] == 0xFF || strlen(g_stSysConf.ble_name) >= 32
      || strlen(g_stSysConf.ble_name) == 0) {

    memset(g_stSysConf.ble_name, 0x0, sizeof(g_stSysConf.ble_name));
    sprintf(g_stSysConf.ble_name, "%s", DEVICE_NAME);
    app_sys_conf_save();
  }
}

void assert_nrf_callback(uint16_t line_num, const uint8_t* p_file_name) {
  ASSERT(p_file_name);
  app_error_handler(0xDEADBEEF, line_num, p_file_name);
}

// void timer_60s_handle(void* p_context) {
//   LOGE("60s\r\n");
//   // app_send_data((uint8_t*)"Hello world\r\n", 13);
// }

void timer_100ms_handle(void* p_context) {
  if (nrf_gpio_pin_read(25) == 0)
    num_key++;
  else {

    if (num_key >= 10) {
      num_key = 0;
      bsp_button_event(BUTTON_LONG);
    } else {
      num_key = 0;
      bsp_button_event(BUTTON_SHORT);
    }
  }
}

void timer_500ms_handle(void* p_context) {
  // static uint16_t us1Scnt = 0;
  // if (stDataNotify.bNotifyed == true)
  //   if (++us1Scnt > 10) {
  //     app_nus_data_send((uint8_t*)"Hello world\r\n", 13);
  //     us1Scnt = 0;
  //   }
  // bsp_board_led_invert(BSP_BOARD_LED_0);
  app_wt_queue_timeout_clean();  // ��̨�����������дָ�ʱ����
  emg_detection();               // �缫Ƭ����쳣����
  cell_detection();  // ��ص����͵ƹⱨ��
}

/************************************************************************************
 *	@brief		��ʱ����ʼ��
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void timer_init(void) {
  saadc_init();
  ret_code_t err_code = app_timer_init();
  APP_ERROR_CHECK(err_code);
  err_code =
    app_timer_create(&m_lsm_timer, APP_TIMER_MODE_REPEATED, lsm_sensor_timeout_handler);
  APP_ERROR_CHECK(err_code);

  err_code =
    app_timer_create(&m_emg_timer, APP_TIMER_MODE_REPEATED, emg_sensor_timeout_handler);
  APP_ERROR_CHECK(err_code);

  err_code =
    app_timer_create(&m_500ms_timer, APP_TIMER_MODE_REPEATED, timer_500ms_handle);
  APP_ERROR_CHECK(err_code);

  err_code =
    app_timer_create(&m_100ms_timer, APP_TIMER_MODE_REPEATED, timer_100ms_handle);
  APP_ERROR_CHECK(err_code);

  err_code = app_timer_start(m_500ms_timer, APP_TIMER_TICKS(500), NULL);
  APP_ERROR_CHECK(err_code);
}

void app_start_lsm_timer(void) {
  app_timer_stop(m_lsm_timer);
  ret_code_t err_code = app_timer_start(m_lsm_timer, APP_TIMER_TICKS(50), NULL);
  APP_ERROR_CHECK(err_code);
  I2C_Enable();
}

void app_stop_lsm_timer(void) {
  ret_code_t err_code = app_timer_stop(m_lsm_timer);
  APP_ERROR_CHECK(err_code);
  I2C_Disable();
}

void app_start_emg_timer(void) {
  app_timer_stop(m_emg_timer);
  ret_code_t err_code = app_timer_start(m_emg_timer, APP_TIMER_TICKS(50), NULL);
  APP_ERROR_CHECK(err_code);
  ADC_Enable();  //  adc
}

void app_stop_emg_timer(void) {
  ret_code_t err_code = app_timer_stop(m_emg_timer);
  APP_ERROR_CHECK(err_code);
  ADC_Disable();
}

void app_stop_scan_timer(void) {
  app_timer_stop(m_scan_manage_timer);
}

void app_start_scan_timer(void) {
  app_timer_stop(m_scan_manage_timer);
  app_timer_start(m_scan_manage_timer, APP_TIMER_TICKS(30000), NULL);
}
void app_io_init(void) {
  nrf_gpio_cfg_output(BLE_CENTRAL_STATE_PIN);  // ��������led
  nrf_gpio_cfg_output(BLE_PERPH_STATE_PIN);    // �ӻ�����led
  nrf_gpio_cfg_output(BLE_POWER_ENABLE);       // ��Դ��������
  // nrf_gpio_cfg_input(BLE_TRANS_PIN, NRF_GPIO_PIN_PULLDOWN);
  nrf_gpio_cfg_input(BUTTON_START, NRF_GPIO_PIN_PULLUP);  // ��������ʹ������
}

void app_ble_perph_conn_state(bool bConn) {
  nrf_gpio_pin_write(BLE_PERPH_STATE_PIN, bConn ? 1 : 0);
}
void app_ble_central_conn_state(bool bConn) {
  nrf_gpio_pin_write(BLE_CENTRAL_STATE_PIN, bConn ? 1 : 0);
}
/*���Ƶ�Ƭ����Դ*/
void app_ble_power_conn_state(bool bConn) {
  nrf_gpio_pin_write(BLE_POWER_ENABLE, bConn ? 1 : 0);
}

void power_management_init(void) {
  ret_code_t err_code;
  err_code = nrf_pwr_mgmt_init();
  APP_ERROR_CHECK(err_code);
}

void idle_state_handler(void) {
  ret_code_t err_code;
  err_code = nrf_ble_lesc_request_handler();
  APP_ERROR_CHECK(err_code);

  // if (NRF_LOG_PROCESS() == false)
  //{
  nrf_pwr_mgmt_run();
  //}
}

static void bsp_event_handler(bsp_event_t event) {
  ret_code_t err_code;
  switch (event) {
  case BSP_EVENT_KEY_0: {
    // NVIC_SystemReset();
    // nrf_delay_ms(1000);
    // nrf_pwr_mgmt_shutdown(NRF_PWR_MGMT_SHUTDOWN_RESET);
    err_code =
      app_timer_start(m_100ms_timer, APP_TIMER_TICKS(100), NULL);  // ������ʱ������
    APP_ERROR_CHECK(err_code);
  } break;
  default:
    break;
  }
}
/************************************************************************************
 *	@brief		�������ܺ���
 *	@details  @state ����״̬
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void bsp_button_event(uint8_t state) {
  switch (state) {
  case BUTTON_LONG:
    app_ble_power_conn_state(false);  // �ػ�
    break;
  case BUTTON_SHORT:

    break;
  default:
    break;
  }
  app_timer_stop(m_100ms_timer);  // �رն�ʱ��
}
// �����Լ�LED��ʼ��
static inline void buttons_leds_init(void) {
  ret_code_t err_code;
  err_code = bsp_init(BSP_INIT_LEDS | BSP_INIT_BUTTONS, bsp_event_handler);
  APP_ERROR_CHECK(err_code);
}

void app_delete_bonds(void) {
  ret_code_t err_code;

  LOGI("Erase bonds\r\n");
  err_code = pm_peers_delete();
  APP_ERROR_CHECK(err_code);
}

/************************************************************************************
 *	@brief		NORDIC ���ڴ����ģ���ʼ��
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
// void balloc_init(void) {
//   ret_code_t err_code;
//
//   err_code = nrf_balloc_init(&m_srv_pool);
//   APP_ERROR_CHECK(err_code);
// }

/**@brief ����BLE�¼��Ĺ��ܡ�
 *
 * @param[in]   p_ble_evt   Bluetooth stack event.
 * @param[in]   p_context   Unused.
 */
static void ble_evt_handler(ble_evt_t const* p_ble_evt, void* p_context) {
  uint16_t conn_handle = p_ble_evt->evt.gap_evt.conn_handle;
  uint16_t role        = ble_conn_state_role(conn_handle);

  // on_ble_evt(conn_handle, p_ble_evt);

  if (role == BLE_GAP_ROLE_PERIPH) {  // �����
    on_ble_peripheral_evt(p_ble_evt);
  } else if ((role == BLE_GAP_ROLE_CENTRAL)  // �ͻ���
             || (p_ble_evt->header.evt_id == BLE_GAP_EVT_ADV_REPORT)) {
    on_ble_central_evt(p_ble_evt);
  }
}

/************************************************************************************
 *	@brief		����Э��ջ��ʼ��
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
static void ble_stack_init(void) {
  ret_code_t err_code;

  err_code = nrf_sdh_enable_request();  // ��������Э��ջ
  APP_ERROR_CHECK(err_code);

  // ʹ��Ĭ����������BLE�ѵ���
  // ��ȡӦ�ó���RAM����ʼ��ַ��
  uint32_t ram_start = 0;
  err_code           = nrf_sdh_ble_default_cfg_set(APP_BLE_CONN_CFG_TAG, &ram_start);
  APP_ERROR_CHECK(err_code);

  // Enable BLE stack.
  err_code = nrf_sdh_ble_enable(&ram_start);
  APP_ERROR_CHECK(err_code);

  LOGD("BLE_STACK_INIT OK, APP RAM available %d Bytes\r\n",
       0x20000000 + NRF_FICR->INFO.RAM * 1024 - ram_start);

  // ΪBLE�¼�ע�ᴦ������.
  NRF_SDH_BLE_OBSERVER(m_ble_observer, APP_BLE_OBSERVER_PRIO, ble_evt_handler, NULL);
}

/************************************************************************************
 *	@brief		�������ܳ�ʼ��
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void app_ble_init(void) {
  // balloc_init();
  ble_stack_init();  // ����Э��ջ��ʼ��
  // btm_cent_init();
  // gap��ʼ��
  gap_params_init();
  gatt_init();
  // �㲥��ʼ��
  advertising_init();
  conn_params_init();
  peer_manager_init();

  sd_ble_gap_tx_power_set(BLE_GAP_TX_POWER_ROLE_SCAN_INIT, BLE_CONN_HANDLE_INVALID, 4);

  sd_ble_opt_set(BLE_GATTC_OPT_UUID_DISC,
                 &(ble_opt_t){ .gattc_opt.uuid_disc.auto_add_vs_enable = 1 });
}

/************************************************************************************
 *	@brief		MCUʱ�ӳ�ʼ��
 *	@details
 *����nrf_drv_config.h�ļ��ж����ʱ��Դ��ʼ��ʱ�ӣ���עCLOCK_CONFIG_LF_SRC����
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
static void clock_init(void) {
  ret_code_t err_code = nrf_drv_clock_init();
  APP_ERROR_CHECK(err_code);

  nrf_drv_clock_lfclk_request(NULL);

  NRF_RTC2->PRESCALER   = 4095;
  // NVIC_SetPriority(RTC2_IRQn, configKERNEL_INTERRUPT_PRIORITY);
  // NRF_RTC2->EVTENSET = RTC_EVTEN_COMPARE0_Msk;
  // NRF_RTC2->INTENSET = RTC_INTENSET_COMPARE0_Msk;
  // NVIC_ClearPendingIRQ(RTC2_IRQn);
  // NVIC_EnableIRQ(RTC2_IRQn);
  NRF_RTC2->TASKS_START = 1;
  nrf_delay_us(47);

  // NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
  // NRF_CLOCK->TASKS_HFCLKSTART    = 1;  // ��������ʱ��
  //// �ȴ��ⲿ��������
  // while (NRF_CLOCK->EVENTS_HFCLKSTARTED == 0) {
  // }
}

int main(void) {
  clock_init();
  log_module_init();

  uint32_t reset_reason = nrf_power_resetreas_get();  // ��ȡ�豸�ĸ�λԭ��
  nrf_power_resetreas_clear(0xffffffff);              // �����λԭ���־λ
  LOGD("RESET REASON:0x%08x\r\n", reset_reason);

  app_fs_init();  // ���ڶ�ȡ��д��Ͳ����־����������ݵ�ģ��
  app_fs_change_addr(APP_SYS_CONF_ADDR, APP_SYS_CONF_ADDR + 0x4000);
  app_sys_conf_load();  //

  // IMU初始化 - 从Flash加载校准参数
  LOGI("Initializing IMU with flash calibration data...\r\n");

  // 强制清除可能存在的错误校准数据（解决欧拉角漂移问题）
  LOGI("Force clearing any corrupted calibration data...\r\n");
  IMU_ForceClearCalibration();

  IMU_InitWithFlashLoad();
  LOGI("IMU initialization completed\r\n");

  // 初始化设备状态
  LOGI("[STATE_TEST] Initializing device state...\r\n");
  app_device_state_reset();
  LOGI("[STATE_TEST] Default device state initialized: EMG=%d, Notify=%d, Ref=%d\r\n",
       g_device_state.emg_data_collection_enabled, g_device_state.notification_enabled,
       g_device_state.reference_num);

  // 尝试恢复之前保存的设备状态
  app_device_state_restore();
  LOGI("[STATE_TEST] After state restore - Current device state: EMG=%d, Notify=%d, "
       "Ref=%d\r\n",
       g_device_state.emg_data_collection_enabled, g_device_state.notification_enabled,
       g_device_state.reference_num);

  // RTC_Init();      // RTC2��ʼ��
  timer_init();                     // ��ʱ����ʼ��
  app_ble_init();                   // ������ʼ��
  app_io_init();                    // ״̬io�ڳ�ʼ��
  app_ble_power_conn_state(true);   // �ϵ�����
  app_ble_perph_conn_state(false);  // �ϵ翪��led��
  buttons_leds_init();

  // ��Դ �͹��ĳ�ʼ������
  power_management_init();
  SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;  ///< �������˯��ģʽ.
  ret_code_t ret_code = sd_power_dcdc_mode_set(NRF_POWER_DCDC_ENABLE);  // ��DCDC
  LOGD("sd_power_dcdc_mode_set ret:%d\r\n", ret_code);
  sd_power_mode_set(NRF_POWER_MODE_LOWPWR);

  // ���ڳ�ʼ��
  app_serialport_init();

  // ȡBLE MAC��ַ
  ble_gap_addr_t addr;
  if (sd_ble_gap_addr_get(&addr) == NRF_SUCCESS) {
    memset((char*)g_stRt.myMac, 0x0, sizeof(g_stRt.myMac));
    sprintf((char*)g_stRt.myMac, "%02X%02X%02X%02X%02X%02X", addr.addr[5], addr.addr[4],
            addr.addr[3], addr.addr[2], addr.addr[1], addr.addr[0]);
  }
  LOGD("APP started . MAC:%s\r\n", (char*)g_stRt.myMac);
  // ��������������ģ�������һ�Σ�����������ֺ�����SN�Ų�һ�£���ᷢ������һ��
  app_periph_proto_pkg(BTM_PERIPH_NAME, (uint8_t*)g_stSysConf.ble_name,
                       strlen(g_stSysConf.ble_name));
  nrf_delay_ms(50);
  app_periph_proto_pkg(BTM_MAC, (uint8_t*)g_stRt.myMac, strlen(g_stRt.myMac));
  nrf_delay_ms(50);
  // ������������ӡ����״̬һ��, ����ͬ��������״̬ ����ȡ���������
  app_cent_cmd_pkg(BTM_BOND_STATE, (uint8_t*)&g_stSysConf.bonded, 1);

  // nrf_delay_ms(2500);
  app_ble_start_adv();
  nrf_delay_ms(1000);
  // app_scan_start();  // ���ӻ�����ֱ�Ӳ�����
  peripheral_init();  // �����ʼ��(adc����̬)

  for (;;) {
    if (g_stRt.bReboot == true) {
      LOGI("[STATE_TEST] Rebooting device - saving current state\r\n");
      app_sys_conf_save();

      // 保存IMU校准参数到Flash
      LOGI("Saving IMU calibration parameters to flash...\r\n");
      IMU_SaveCalibrationToFlash();
      LOGI("IMU calibration parameters saved\r\n");

      // 保存设备工作状态
      LOGI(
        "[STATE_TEST] Saving device state before reboot: EMG=%d, Notify=%d, Ref=%d\r\n",
        g_device_state.emg_data_collection_enabled, g_device_state.notification_enabled,
        g_device_state.reference_num);
      app_device_state_save();

      LOGI("[STATE_TEST] Rebooting in 1 second...\r\n");
      nrf_delay_ms(1000);
      NVIC_SystemReset();
    }
    idle_state_handler();  // 低功耗处理器空闲
  }
}