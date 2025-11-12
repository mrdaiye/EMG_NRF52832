#include "main.h"
#include "nrf_log.h"
#include "nrf_drv_uart.h"
#include "app_serialport.h"
#include "app_protocol.h"
#include "app_uart.h"
#include "app_fstorage.h"
#include "app_utils.h"
#include "ble_nus.h"

btm_tx_elem_t g_astUartTxQueue[SERIALPORT_TX_QUEUE_SIZE];

uint8_t           g_aucUartRxBuf[UART_RX_BUF_SIZE];
volatile uint16_t g_usUartRxConter = 0;

static volatile uint16_t s_usTxCount = 0;  // 串口待发数据条数

APP_TIMER_DEF(m_uart_rx_timer);
APP_TIMER_DEF(m_uart_tx_timer);

void timer_uart_queue_tx_handle(void* p_context) {
  int      i, j;
  uint16_t usLen = 0;

  if (s_usTxCount == 0) {
    return;
  }

  for (i = 0; i < SERIALPORT_TX_QUEUE_SIZE; i++) {
    if (g_astUartTxQueue[i].waitProc == true) {
      usLen                        = g_astUartTxQueue[i].data_len;
      g_astUartTxQueue[i].waitProc = false;
      s_usTxCount--;

      for (j = 0; j < usLen; j++) {
        app_uart_put(g_astUartTxQueue[i].data[j]);
      }

      return;
    }
  }
}
/*  发送数据包格式
typedef struct {
  uint8_t  data[BTM_Q_BUF_SIZE];
  uint16_t data_len;
  bool     waitProc;
  uint8_t  pad;
  uint16_t uuid;
  uint16_t pad2;
} btm_tx_elem_t;  */
void app_serialport_send(uint8_t* pData, uint16_t usLen) {
  for (int i = 0; i < SERIALPORT_TX_QUEUE_SIZE; i++) {
    if (g_astUartTxQueue[i].waitProc == false) {
      memcpy(g_astUartTxQueue[i].data, pData, usLen);
      g_astUartTxQueue[i].data_len = usLen;
      g_astUartTxQueue[i].waitProc = true;

      g_astUartTxQueue[i].data[usLen] = 0;  // 加个结尾
      s_usTxCount++;

      return;
    }
  }
}

/**
 * @brief		串口接收回调处理
 * @details	MCU串口收到GNSS芯片发过来的NMEA数据后的，进行的事件处理回调
 *
 * @param[in]	p_event 回调参数
 * @retval		void
 * @see		uart_init
 */
void uart_event_handle(app_uart_evt_t* p_event) {
  // uint32_t       err_code;

  switch (p_event->evt_type) {
  case APP_UART_DATA_READY:
    app_timer_stop(m_uart_rx_timer);
    app_timer_start(m_uart_rx_timer, APP_TIMER_TICKS(2), NULL);
    break;

  case APP_UART_COMMUNICATION_ERROR:
    LOGE("UART_COMMUNICATION_ERROR\r\n");
    //  APP_ERROR_HANDLER(p_event->data.error_communication);
    break;

  case APP_UART_FIFO_ERROR:
    LOGE("UART_FIFO_ERROR\r\n");
    //  APP_ERROR_HANDLER(p_event->data.error_code);
    break;

  default:
    break;
  }
}

#define MAX_BLE_PKG_SIZE 188
static uint8_t s_aucBtmTxBuf[MAX_BLE_PKG_SIZE];

void app_periph_proto_pkg(uint8_t cmd, uint8_t* pBuf, uint32_t len) {  // 串口打印
  memset(s_aucBtmTxBuf, 0x0, MAX_BLE_PKG_SIZE);

  s_aucBtmTxBuf[0] = 0x01;  // 到52832的固定协议头
  s_aucBtmTxBuf[1] = 0x00;  // 00:外设传输   01：主端传输
  s_aucBtmTxBuf[2] = len + 1;
  s_aucBtmTxBuf[3] = cmd;
  memcpy(s_aucBtmTxBuf + 4, pBuf, len);
  s_aucBtmTxBuf[len + 4] = chksum8(s_aucBtmTxBuf + 2, len + 2);

  app_serialport_send(s_aucBtmTxBuf, len + 5);  // 串口数据发送
}

void app_cent_cmd_pkg(uint8_t cmd, uint8_t* pBuf, uint32_t len) {
  memset(s_aucBtmTxBuf, 0x0, MAX_BLE_PKG_SIZE);

  s_aucBtmTxBuf[0] = 0x01;  // 到52832的固定协议头
  s_aucBtmTxBuf[1] = 0x01;  // 00:外设传输   01：主端传输
  s_aucBtmTxBuf[2] = len + 1;
  s_aucBtmTxBuf[3] = cmd;
  memcpy(s_aucBtmTxBuf + 4, pBuf, len);
  s_aucBtmTxBuf[len + 4] = chksum8(s_aucBtmTxBuf + 2, len + 2);

  app_serialport_send(s_aucBtmTxBuf, len + 5);
}

/**
 * @brief		串口发送
 * @details	serialPlot绘制上位机使用
 *
 * @param[in]
 * @retval
 * @see
 */
void serialplot_cent_pkg(uint8_t* pBuf, uint32_t len) {
  memset(s_aucBtmTxBuf, 0x0, MAX_BLE_PKG_SIZE);
  memcpy(s_aucBtmTxBuf, pBuf, len);
  app_serialport_send(s_aucBtmTxBuf, len);
}

/************************************************************************************
 *	@brief     串口数据处理
 *	@details
 *
 *|头|目标|长度|命令字|数据|校验|
|:--:|:--:|:--:|:--:|:--:|:--:|
|0x01|0x00:外设 0x01:主端|cmd+data长度|cmd| data|长度位开始到校验前的所有字节checksum8|
 *
 *	@param		pData
 *	@param		iLen
 *	@retval		void
 ***********************************************************************************/
void app_uart_data_proc(uint8_t* pData, uint32_t iLen) {
  int      iDataLen  = pData[2] - 1;
  uint16_t usTxChar  = 0;
  uint8_t  aucTmp[4] = { 0 };
  bool     bSw       = false;

  if (pData[0] == 0x01 && iDataLen == iLen - 5) {
    if (pData[1] == 0x00) {
      switch (pData[3]) {
      case BTM_MAC:
        app_periph_proto_pkg(BTM_MAC, (uint8_t*)g_stRt.myMac, strlen(g_stRt.myMac));
        break;

      case BTM_PERIPH_NAME:
        if (iDataLen > 1) {
          memset(g_stSysConf.ble_name, 0x0, sizeof(g_stSysConf.ble_name));
          memcpy(g_stSysConf.ble_name, pData + 4, iDataLen);
          g_stRt.bReboot = true;
        } else {
          app_periph_proto_pkg(BTM_PERIPH_NAME, (uint8_t*)g_stSysConf.ble_name,
                               strlen(g_stSysConf.ble_name));
        }
        break;

      case BTM_PERIPH_TRANS:                     // 外设传输
        app_nus_data_send(pData + 4, iDataLen);  // nus-notifiy
        break;

      default:
        break;
      }
    } else {
      switch (pData[3]) {
      case BTM_UNBOND_DEV:  // 主端解绑
        btm_cent_unbond();
        break;

      case BTM_SCAN_SW:  // 主端扫描开关
        if (iDataLen >= 1) {
          bSw = pData[4] ? true : false;
          if (g_stSysConf.scanEnable != bSw) {
            g_stSysConf.scanEnable = bSw;
            app_sys_conf_save();
          }
        } else {
          aucTmp[0] = g_stSysConf.scanEnable ? 0x01 : 0x00;
          app_periph_proto_pkg(BTM_SCAN_SW, (uint8_t*)aucTmp, 1);
        }
        break;

      case BTM_CENT_TRANS:                      // 主端传输
        usTxChar = (pData[4] << 8) | pData[5];  // 句柄？

        // 发送或遇忙入队列
        if (btm_cent_send_data(usTxChar, pData + 6, iDataLen - 2) == NRF_ERROR_BUSY) {
          btm_tx_enqueue(usTxChar, pData + 6, iDataLen - 2);
        }
        break;

      case BTM_CENT_RESTART_SCAN:  // 重新启动扫描
        LOGI("restart_scan!!!\r\n");
        btm_cent_restart_scan();
        break;

      default:
        break;
      }
    }
  } else {
    // TODO:  透传处理
  }
}

void app_uart_proc(void* p_context) {
  while (app_uart_get(&g_aucUartRxBuf[g_usUartRxConter]) == NRF_SUCCESS) {
    g_usUartRxConter++;
    if (g_usUartRxConter >= UART_RX_BUF_SIZE) {
      LOGI("UART_RX_CNT:%d\r\n", g_usUartRxConter);
      // LOGHEX("UART_RX", 16, g_aucUartRxBuf, g_usUartRxConter);
      app_uart_data_proc(g_aucUartRxBuf, g_usUartRxConter);  // 串口数据拆包
      g_usUartRxConter = 0;
    }
  }

  if (g_usUartRxConter) {
    LOGI("UART_RX_CNT:%d\r\n", g_usUartRxConter);
    // LOGHEX("UART_RX", 16, g_aucUartRxBuf, g_usUartRxConter);
    app_uart_data_proc(g_aucUartRxBuf, g_usUartRxConter);  // 串口数据拆包
    g_usUartRxConter = 0;
  }
}

/**
 * @brief		GNSS用到的串口的初始化
 *
 */
void app_serialport_init(void) {
  uint32_t err_code;

  // clang-format off
  const app_uart_comm_params_t comm_params = { 
    RX_PIN_NUMBER,
    TX_PIN_NUMBER,
    UART_PIN_DISCONNECTED,//RTS_PIN_NUMBER,
    UART_PIN_DISCONNECTED,//CTS_PIN_NUMBER,
    NRF_UART_HWFC_DISABLED,
    false,
#if defined(UART_PRESENT)
    NRF_UART_BAUDRATE_115200
#else
    NRF_UARTE_BAUDRATE_115200
#endif
  };
  // clang-format on

  APP_UART_FIFO_INIT(&comm_params, UART_RX_BUF_SIZE, UART_TX_BUF_SIZE,
                     uart_event_handle, APP_IRQ_PRIORITY_MID, err_code);
  APP_ERROR_CHECK(err_code);

  err_code = app_timer_create(&m_uart_tx_timer, APP_TIMER_MODE_REPEATED,
                              timer_uart_queue_tx_handle);  // 串口数据发送
  APP_ERROR_CHECK(err_code);

  err_code = app_timer_start(m_uart_tx_timer, APP_TIMER_TICKS(100), NULL);
  APP_ERROR_CHECK(err_code);
  err_code =
    app_timer_create(&m_uart_rx_timer, APP_TIMER_MODE_SINGLE_SHOT, app_uart_proc);
  APP_ERROR_CHECK(err_code);  // 串口数据拆包转发
}
