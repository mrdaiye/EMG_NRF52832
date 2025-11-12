#ifndef __NORDIC_COMM_H__
#define __NORDIC_COMM_H__

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stddef.h>
#include <ctype.h>

#include "sdk_config.h"
#include "nordic_common.h"
#include "app_timer.h"
#include "nrf_pwr_mgmt.h"
#include "nrf_delay.h"
#include "boards.h"
#include "nrf_fstorage.h"
#include "fds.h"
#include "nrf_log.h"
#include "nrf_log_ctrl.h"
#include "nrf_log_default_backends.h"
#include "nrf_ble_lesc.h"
// #include "board_rtc.h"

#include "bsp_btn_ble.h"
#include "ble_bas.h"
#include "ble.h"
#include "ble_advdata.h"
#include "ble_advertising.h"
#include "ble_conn_params.h"
#include "ble_conn_state.h"
#include "ble_hci.h"
#include "ble_dfu.h"
#include "ble_dis.h"
#include "ble_srv_common.h"
#include "ble_lbs.h"
#include "ble_nus.h"

#include "nrf_sdh.h"
#include "nrf_sdh_soc.h"
#include "nrf_sdh_ble.h"
#include "nrf_ble_gatt.h"
#include "nrf_balloc.h"
#include "nrf_ble_scan.h"
#include "nrf_power.h"
#include "nrf_drv_clock.h"
#include "nrf_ble_qwr.h"

#include "nrf_drv_saadc.h"
#include "nrf_drv_ppi.h"
#include "nrf_drv_timer.h"
#include "board_adc.h"
#include "nrf_drv_twi.h"

#include "nrf_dfu_settings.h"
#include "nrf_dfu_mbr.h"
#include "nrf_bootloader_info.h"
#include "crc32.h"
#include "nrf_dfu_utils.h"
#include "app_serialport.h"

#include "app_error.h"
#include "mbedtls/base64.h"
#include "nrf.h"
#include "bsp.h"
#include "cJSON.h"
#include "log.h"

#if defined(UART_PRESENT)
#include "nrf_uart.h"
#endif
#if defined(UARTE_PRESENT)
#include "nrf_uarte.h"
#endif

#define APP_VERSION "1.1.5"

#define UART_TX_BUF_SIZE 256 /**< UART TX buffer size. */
#define UART_RX_BUF_SIZE 256 /**< UART RX buffer size. */

// ֧�ֵķ��书��: -40dBm, -20dBm, -16dBm, -12dBm, -8dBm, -4dBm, 0dBm, +3dBm and +4dBm.
#define TX_POWER_LEVEL (4)

#define APP_SYS_CONF_VER  241016
#define APP_SYS_CONF_ADDR 0x6E000  // ϵͳ���ñ������ã�FLASH 440KB��ʼ��1��Page

// #define MIN_CONN_INTERVAL 6  //(uint16_t) MSEC_TO_UNITS(8, UNIT_1_25_MS)
// #define MIN_CONN_INTERVAL (uint16_t) MSEC_TO_UNITS(8, UNIT_1_25_MS)
// #define MAX_CONN_INTERVAL (uint16_t) MSEC_TO_UNITS(50, UNIT_1_25_MS)
#define MIN_CONN_INTERVAL (uint16_t)MSEC_TO_UNITS(15, UNIT_1_25_MS)
#define MAX_CONN_INTERVAL (uint16_t)MSEC_TO_UNITS(15, UNIT_1_25_MS)
// #define SUPER_TIMEOUT     (uint16_t) MSEC_TO_UNITS(30000, UNIT_10_MS)
#define SUPER_TIMEOUT     (uint16_t)MSEC_TO_UNITS(2000, UNIT_10_MS)

#define STATIC_PASSKEY "001234"

#define MAX_SCAN_EXP_LEN 64 /**< ���ɨ����ͷ����ʽ���� */

#define BTM_Q_BUF_SIZE           256
#define SERIALPORT_TX_QUEUE_SIZE 5
#define BTM_CENT_TX_QUEUE_SIZE   10

#define BUTTON_LONG  2
#define BUTTON_SHORT 3
typedef struct {
  uint8_t  data[BTM_Q_BUF_SIZE];
  uint16_t data_len;
  bool     waitProc;
  uint8_t  pad;
  uint16_t uuid;
  uint16_t pad2;
} btm_tx_elem_t;

typedef enum {
  BTM_SCAN_DEV          = 0xB1,  // ɨ��ָ�����ƿ�ͷ�������豸
  BTM_DEV_LIST          = 0xB2,  // ����ɨ�赽�������豸  ����:����(���32)+MAC(6)
  BTM_CONN_DEV          = 0xB3,  // ��������ָ��MAC�������豸 ����:MAC(6)
  BTM_DISC_DEV          = 0xB4,  // ���˶Ͽ������豸����
  BTM_BOND_DEV          = 0xB5,  // ���˰������豸 ����:MAC(6)  ��������Ϊ��ѯ
  BTM_UNBOND_DEV        = 0xB6,  // ���˽�������豸
  BTM_CENT_TRANS        = 0xB8,  // ��������͸�� CHAR: 0xXXXX(uint16) + data
  BTM_CENT_RESP         = 0xB9,  // ����͸����Ӧ 0���ɹ�   ������ʧ��
  BTM_BONDED_MAC        = 0xBA,  // �����Ѱ󶨵��豸
  BTM_CENT_RESTART_SCAN = 0xBB,  // ��������ɨ��
  BTM_BOND_STATE        = 0xBC,  // �����Ƿ���豸
  BTM_SCAN_SW           = 0xBD,  // ����ɨ�蹦�ܿ���

  BTM_MAC          = 0xC1,  // ��ѯ����ģ��MAC
  BTM_PERIPH_NAME  = 0xC2,  // ���û��ѯ��������
  BTM_PERIPH_SW    = 0xC3,  // ���������㲥
  BTM_PERIPH_TRANS = 0xC8,  // �Ӷ�����͸��  CHAR: 0xXXXX(uint16) + data
  BTM_PERIPH_RESP  = 0xC9,  // �Ӷ�͸����Ӧ 0���ɹ�   ������ʧ��

  BTM_EMG          = 0xCA,  // ����emg�ɼ�
  BTM_Attitude     = 0xCB,  // ������̬�ɼ�
  BTM_EMG_Attitude = 0xCC,  // �������вɼ�
} BTM_CMD_CODE;

typedef struct {
  union {
    uint8_t      auc8[4];
    unsigned int ui32;
  } u;
} z_u32_t;

typedef struct {
  uint32_t crc;
  uint32_t conf_ver;
  char     ble_name[32];
  char     scanNameFilter[MAX_SCAN_EXP_LEN];
  uint8_t  bondPrinterMac[BLE_GAP_ADDR_LEN];
  bool     bonded;      // �Ƿ�󶨴�ӡ��
  bool     scanEnable;  // �Ƿ�������ɨ��
  uint8_t  pad[2];      // ����
} app_sys_conf_t;

typedef struct {
  uint8_t  flags;      /**< ״̬��־  */
  uint8_t  bleMaxMtu;  /**< ��ǰ���ӿ����շ������MTU */
  uint16_t hBleConn;   /**< BLE ����HANDLE */
  char     myMac[16];  // mac��ַ
  bool     bReboot;
  uint8_t  pad[3];
} app_runtime_t;

extern app_runtime_t g_stRt;

extern app_sys_conf_t g_stSysConf;

#include "app_device_state.h"

void     PPI_CONFIG(void);
void     app_sys_conf_save(void);
void     app_sys_conf_default(void);
void     app_sys_conf_load(void);
void     app_ble_perph_conn_state(bool bConn);
void     app_ble_central_conn_state(bool bConn);
void     app_delete_bonds(void);
uint64_t get_now(void);
void     app_stop_scan_timer(void);
void     app_start_scan_timer(void);
void     app_start_lsm_timer(void);
void     app_stop_lsm_timer(void);
void     app_start_emg_timer(void);
void     app_stop_emg_timer(void);
void     bsp_button_event(uint8_t state);

#endif
