#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "nrf_drv_twi.h"
#include "lsm6ds3tr_c_read_data_polling.h"
#include "lsm6ds3tr-c_reg.h"

static void mergeRegisterAndData(uint8_t* pTxBuf, uint8_t regAddr, uint8_t* pData,
                                 uint16_t dataLen);
#define TWI_MAX_NUM_TX_BYTES 14  // TWI TX buffer size
#define TWI_TIMEOUT          10000

// TWI驱动程序实例ID,ID和外设编号对应，0:TWI0  1:TWI1
#define TWI_INSTANCE_ID 0
// TWI传输完成标志
static volatile bool       m_xfer_done = false;
// 定义TWI驱动程序实例，名称为m_twi
static const nrf_drv_twi_t m_twi       = NRF_DRV_TWI_INSTANCE(TWI_INSTANCE_ID);
uint8_t                    buffer_write[64];
// TWI事件处理函数
void twi_handler(nrf_drv_twi_evt_t const* p_event, void* p_context) {
  // 判断TWI事件类型
  switch (p_event->type) {
  // 传输完成事件
  case NRF_DRV_TWI_EVT_DONE:
    m_xfer_done = true;  // 置位传输完成标志
    // LOGI("LSM m_xfer_done = true\r\n");
    break;
  case NRF_DRV_TWI_EVT_ADDRESS_NACK:
    LOGI("address false!\r\n");
    break;
  case NRF_DRV_TWI_EVT_DATA_NACK:
    LOGI("data false!\r\n");
    break;
  default:
    LOGI("false!\r\n");
    break;
  }
}
// TWI初始化
void twi_master_init(void) {
  ret_code_t                 err_code;
  // 初始化TWI配置结构体
  const nrf_drv_twi_config_t twi_config = {
    .scl                = TWI_SCL_M,              // 配置TWI SCL引脚
    .sda                = TWI_SDA_M,              // 配置TWI SDA引脚
    .frequency          = NRF_DRV_TWI_FREQ_100K,  // 配置TWI时钟频率
    .interrupt_priority = APP_IRQ_PRIORITY_HIGH,  // TWI中断优先级设置
    .clear_bus_init     = false,                  // 初始化期间不发送9个SCL时钟
    .hold_bus_uninit    = false,
  };
  // 初始化TWI
  err_code = nrf_drv_twi_init(&m_twi, &twi_config, twi_handler, NULL);
  APP_ERROR_CHECK(err_code);
  // 使能TWI
  nrf_drv_twi_enable(&m_twi);
  LOGD("TWI_suceees\r\n");
}

/***********************************
 * 功  能 : 写lsm寄存器
 * 参  数 : register_address[in]：寄存器地址    value[in]：写入的数据
 * 返回值 : true:写数据成功,false：写入失败
 *************************************************************************/
/*
 * @brief  Write generic device register (platform dependent)
 *
 * @param  handle    customizable argument. In this examples is used in
 *                   order to select the correct sensor bus handler.
 * @param  reg       register to write
 * @param  bufp      pointer to data to write in register reg
 * @param  len       number of consecutive register to write
 *
 */
int32_t platform_write(uint8_t reg, uint8_t* bufp, uint16_t len) {
  ret_code_t err_code;
  m_xfer_done = false;
  // TWI传输TX,写入数据到对应地址

  memset(buffer_write, 0x0, sizeof(buffer_write));
  mergeRegisterAndData(buffer_write, reg, bufp, len);  // 合并寄存器地址和待写入数据
  err_code = nrf_drv_twi_tx(&m_twi, LSM6DS3TR_C_I2C_ID, buffer_write, len + 1, false);
  // 等待TWI总线传输完成
  while (m_xfer_done == false) {
  }
  if (NRF_SUCCESS != err_code) {
    LOGD("write false\r\n");
    return 1;
  }
  return 0;
}
/*************************************************************************
 * 功  能 : 读lsm寄存器
 * 参  数 : register_address[in]：寄存器地址
 *        : * destination[out]  ：指向保存读取数据的缓存
 *        : number_of_bytes[in] ：读取的数据长度
 * 返回值 : true:操作成功,false：操作失败
 *************************************************************************/
/*
 * @brief  Read generic device register (platform dependent)
 *
 * @param  handle    customizable argument. In this examples is used in
 *                   order to select the correct sensor bus handler.
 * @param  reg       register to read
 * @param  bufp      pointer to buffer that store the data read
 * @param  len       number of consecutive register to read
 *
 */
int32_t platform_read(uint8_t reg, uint8_t* bufp, uint16_t len) {
  ret_code_t err_code;
  // TWI传输完成标志设置为false
  m_xfer_done = false;
  // TWI传输TX,CPU对对应lsm发地址进行寻址
  err_code    = nrf_drv_twi_tx(&m_twi, LSM6DS3TR_C_I2C_ID, &reg, 1, true);
  // 等待TWI总线传输完成
  while (m_xfer_done == false)
    ;
  if (err_code != NRF_SUCCESS) {
    LOGD("READ FALSE=%d\r\n", err_code);
    return 1;
  }
  // TWI传输完成标志设置为false
  m_xfer_done = false;
  // TWI传输RX,CPU从对应的地址读取数据
  err_code    = nrf_drv_twi_rx(&m_twi, LSM6DS3TR_C_I2C_ID, bufp, len);
  // 等待TWI总线传输完成
  while (m_xfer_done == false)
    ;
  if (err_code != NRF_SUCCESS) {
    LOGD("READ FALSE=%d\r\n", err_code);
    return 2;
  }
  return 0;
}

void tx_com(uint8_t* tx_buffer, uint16_t len) {
  LOGD("tx_buffer=%s\r\n", tx_buffer);
}

/**
 @brief 开启TWI(I2C)
 @param 无
 @return 无
*/
void I2C_Enable(void) {
  nrf_drv_twi_enable(&m_twi);
}

/**
 @brief 禁用TWI(I2C)
 @param 无
 @return 无
*/
void I2C_Disable(void) {
  nrf_drv_twi_disable(&m_twi);
}

// 初始化姿态传感器
void platform_init(void) {
  twi_master_init();
}
/**
 @brief 合并寄存器地址和待写入数据
 @param pTxBuf -[in] 写入缓冲区
 @param regAddr -[in] 寄存器地址
 @param pData -[in] 写入数据
 @param dataLen -[in] 写入数据长度
 @return 无
*/
static void mergeRegisterAndData(uint8_t* pTxBuf, uint8_t regAddr, uint8_t* pData,
                                 uint16_t dataLen) {
  pTxBuf[0] = regAddr;
  memcpy((pTxBuf + 1), pData, dataLen);
}
/*********************************************************************
 * LOCAL FUNCTIONS
 */
/**
 @brief 定时器中断处理回调函数
 @param 无
 @return 无
*/
void lsm_sensor_timeout_handler(void* arg) {
  UNUSED_PARAMETER(arg);
  // lsm6ds3tr_c_read_data_polling();
  cell_detection();
  emg_detection();
}
