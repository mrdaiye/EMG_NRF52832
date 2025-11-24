/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-11-29 14:19:59
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-12 15:47:54
 */
#include "app_function.h"
#include "main.h"
#include "board_adc.h"
#include "lsm6ds3tr-c_reg.h"
#include "lsm6ds3tr_c_read_data_polling.h"
#include "IMU.h"
#include "app_serialport.h"
#include "ble_nus.h"
#include "app_fstorage.h"
#include "app_protocol.h"

#define TX_BUF_DIM      100
#define REFERENCE_BUF   40
#define SAMPLING_PERIOD 0.05

int16_t        data_raw_acceleration[3];
int16_t        data_raw_angular_rate[3];
// static int16_t data_raw_temperature;
static float   acceleration_mg[3];
static float   angular_rate_mdps[3];
// static float   temperature_degC;
static uint8_t whoamI, rst;
static uint8_t tx_buffer[TX_BUF_DIM];  // 发送buffer
int16_t        reference_num = 0;      // 保存参考值，改为全局变量以便保存和恢复
stmdev_ctx_t   dev_ctx;
All_flag       my_flag   = { 0 };  // 错误flag
int16_t        cell_num  = 0;      // 电池采集数据
int16_t        emg_num   = 0;      // 肌电采集数据
uint8_t        num_flag  = 0;      // 读取初始值flag
float          ol_lsm[3] = { 0 };
static bool    debug_print_enabled = true;  // 调试打印开关

#pragma pack(1)  // 单字节对齐

typedef struct _Frame {
  uint8_t head;  // head也可以为uint16、uint32。这里假设为0xA5（随便你怎么定）
  uint8_t type;  // 数据类型标记（推荐定义为枚举类型）
  uint8_t len;   // 下面的data内存区的长度
  uint8_t data[1];
  // data[len]为校验和
} Frame;  // 报文主体结构

#pragma pack()  // 对齐结束

#pragma pack(1)  // 单字节对齐
typedef struct _Info {
  // int     ACC[3];  // 加速度
  // int     ANG[3];  // 角度
  int16_t imu_lsm[3];
  int16_t cell;  // 电池电压
  int16_t emg;   // 肌电信号
} Info;
#pragma pack()  // 对齐结束

/**
 @brief 外设初始化函数
 @param 无
 @return 无
*/
void peripheral_init(void) {
  platform_init();  //  twi初始化
  lsm_init();       //  姿态传感器初始化
  // ADC_Disable();
  I2C_Disable();
  LOGD("peripheral_init success\r\n");
}
/**
 @brief 定时器中断处理回调函数  (暂时用于数据整合)
 @param 无
 @return 无
*/
void emg_sensor_timeout_handler(void* arg) {
  UNUSED_PARAMETER(arg);
  static uint32_t last_save_time = 0;
  uint32_t        current_time   = NRF_RTC2->COUNTER;

  // 更新设备状态
  g_device_state.emg_data_collection_enabled = true;
  g_device_state.notification_enabled        = stDataNotify.bNotifyed;
  g_device_state.reference_num               = reference_num;

  Frame* pFrame = (Frame*)tx_buffer;
  pFrame->head  = 0xA5;          // 包头
  pFrame->type  = 2;             // data数据类型为结构体类型
  pFrame->len   = sizeof(Info);  // 长度
  Info* pInfo   = (Info*)pFrame->data;
  lsm6ds3tr_c_read_data_polling();
  if (num_flag == 1) {
    reference_num = emg_num;
    num_flag      = 0;
    LOGD("reference_num %d\r\n", reference_num);
  }
  pInfo->imu_lsm[0] = ol_lsm[0];
  pInfo->imu_lsm[1] = ol_lsm[1];
  pInfo->imu_lsm[2] = ol_lsm[2];
  // LOGD("P =%ld, R =%ld,R = %ld\r\n", pInfo->imu_lsm[0], pInfo->imu_lsm[1],
  //      pInfo->imu_lsm[2]);
  pInfo->cell       = cell_num;
  pInfo->emg        = emg_num - reference_num;
  if (stDataNotify.bNotifyed == true) {
    app_nus_data_send((uint8_t*)pFrame, pFrame->len + 3);
    // serialplot_cent_pkg((uint8_t*)&emg_num, sizeof(uint16_t));

    // 每30秒自动保存一次状态，用于测试状态恢复功能
    if ((current_time - last_save_time) > 30 * 32768) {  // RTC2使用32768Hz时钟
      last_save_time = current_time;
      LOGI("[STATE_TEST] Auto-saving device state: EMG=%d, Notify=%d, Ref=%d\r\n",
           g_device_state.emg_data_collection_enabled,
           g_device_state.notification_enabled, g_device_state.reference_num);
      app_device_state_save();
    }
  }
}

/**
 @brief 接受拆包函数
 @param 无
 @return 无
*/
void nus_rx_pack_proc(uint8_t* pData, uint32_t iLen)  // 拆包   ,传入ilen为pdata大小
{
  int iDataLen = pData[2];
  if (pData[0] == 0xA5 && iDataLen == iLen - 3) {
    switch (pData[1]) {
    case 0x01: {
    } break;
    case 0x02: {
      // log_hexdump("RX2APP", 16, pData, iLen); // 临时禁用十六进制转储以便查看调试输出
    } break;
    case 0x03: {
      switch (pData[3]) {
      case 0x01: {
        num_flag = 1;
      } break;
      case 0x02:
        break;
      case 0x03: {
        app_stop_emg_timer();
        app_stop_lsm_timer();
        app_start_emg_timer();
        app_start_lsm_timer();
      } break;
      case 0x04: {
        app_stop_emg_timer();
        ADC2_Enable();  // 开启电池adc采集；
        app_stop_lsm_timer();
      } break;
      default:
        break;
      }
      break;
    case 0x04: {

    } break;
    default:
      break;
    }
    }
  } else {
    // 包错误
  }
}

/**
 @brief 电池电量低灯光警报
 @param 无
 @return 无
*/
void cell_detection(void) {
  if (my_flag.Cell_error) {
    nrf_gpio_pin_toggle(19);
    //    LOGE("The battery is low.\r\n");
  }
}

/**
 @brief 电极片佩戴异常警报
 @param 无
 @return 无
*/
void emg_detection(void) {
  if (my_flag.EMG_error) {
    nrf_gpio_pin_set(19);
    // LOGE("The emg is error.\r\n"); // 暂时注释EMG错误输出，避免影响调试信息显示
  }
}

/**
 @brief 姿态传感器初始化函数
 @param 无
 @return 无
*/
void lsm_init(void) {
  // 初始化lsm，初始化过程中会验证lsm的ID
  dev_ctx.write_reg = platform_write;
  dev_ctx.read_reg  = platform_read;
  LOGD("write and read init sucees\r\n");
  /* Wait sensor boot time */
  /* Check device ID */
  whoamI = 0;
  lsm6ds3tr_c_device_id_get(&dev_ctx, &whoamI);
  // LOGD("res=%d\r\n", res);
  while (whoamI != LSM6DS3TR_C_ID) {
    lsm6ds3tr_c_device_id_get(&dev_ctx, &whoamI);
  }; /*manage here device not found */
  /* Restore default configuration */
  lsm6ds3tr_c_reset_set(&dev_ctx, PROPERTY_ENABLE);
  do {
    lsm6ds3tr_c_reset_get(&dev_ctx, &rst);
  } while (rst);
  /*  Enable Block Data Update */
  lsm6ds3tr_c_block_data_update_set(
    &dev_ctx, PROPERTY_ENABLE); /*输出寄存器直到读取MSB和LSB才更新*/
  /* Set full scale */
  lsm6ds3tr_c_xl_full_scale_set(&dev_ctx, LSM6DS3TR_C_2g);      /*加速度计量程+-2g*/
  lsm6ds3tr_c_gy_full_scale_set(&dev_ctx, LSM6DS3TR_C_2000dps); /*角速度量程2000dps*/
  /* Set Output Data Rate for Acc and Gyro */
  lsm6ds3tr_c_xl_data_rate_set(&dev_ctx, LSM6DS3TR_C_XL_ODR_12Hz5);
  /*加速度输出速率12.5Hz*/
  lsm6ds3tr_c_gy_data_rate_set(&dev_ctx, LSM6DS3TR_C_GY_ODR_12Hz5);
  /*角速度输出速率12.5*/
  /* Accelerometer - analog filter */
  lsm6ds3tr_c_xl_filter_analog_set(&dev_ctx, LSM6DS3TR_C_XL_ANA_BW_400Hz);
  /*加速度计模拟链带宽选择400Hz*/
  /* Accelerometer - LPF1 + LPF2 path - 调整为适中的低通滤波 */
  lsm6ds3tr_c_xl_lp2_bandwidth_set(&dev_ctx, LSM6DS3TR_C_XL_LOW_NOISE_LP_ODR_DIV_9);
  /*截止频率约1.39Hz，提供适中的滤波效果，平衡稳定性和响应性*/
  /* Gyroscope - filtering chain - 禁用高通滤波器 */
  lsm6ds3tr_c_gy_band_pass_set(&dev_ctx, LSM6DS3TR_C_HP_DISABLE_LP1_NORMAL);
  /*禁用高通滤波器，使用正常低通滤波模式，减少高频噪声*/
  /* Read samples in polling mode (no int) */
  /* 初始化IMU滤波器系统 */
  IMU_FilterInit();
  LOGD("LSM init sucess\r\n");
}

/**
 @brief 姿态传感器数据读取函数
 @param 无
 @return 无
*/
void lsm6ds3tr_c_read_data_polling() {
  /*轮询读取*/
  /* Read output only if new value is available */
  lsm6ds3tr_c_status_reg_t reg;
  lsm6ds3tr_c_status_reg_get(&dev_ctx, &reg);
  if (reg.xlda) {
    /* Read magnetic field data */
    memset(data_raw_acceleration, 0x00, 3 * sizeof(int16_t));
    lsm6ds3tr_c_acceleration_raw_get(&dev_ctx, data_raw_acceleration);
    acceleration_mg[0] = lsm6ds3tr_c_from_fs2g_to_mg(data_raw_acceleration[0]);
    acceleration_mg[1] = lsm6ds3tr_c_from_fs2g_to_mg(data_raw_acceleration[1]);
    acceleration_mg[2] = lsm6ds3tr_c_from_fs2g_to_mg(data_raw_acceleration[2]);
  }
  if (reg.gda) {
    /* Read magnetic field data */
    memset(data_raw_angular_rate, 0x00, 3 * sizeof(int16_t));
    lsm6ds3tr_c_angular_rate_raw_get(&dev_ctx, data_raw_angular_rate);
    angular_rate_mdps[0] = lsm6ds3tr_c_from_fs2000dps_to_mdps(data_raw_angular_rate[0]);
    angular_rate_mdps[1] = lsm6ds3tr_c_from_fs2000dps_to_mdps(data_raw_angular_rate[1]);
    angular_rate_mdps[2] = lsm6ds3tr_c_from_fs2000dps_to_mdps(data_raw_angular_rate[2]);
  }
  IMU_Updata(acceleration_mg[0], acceleration_mg[1], acceleration_mg[2],
             angular_rate_mdps[0], angular_rate_mdps[1], angular_rate_mdps[2],
             SAMPLING_PERIOD);  // 姿态解算
  
  /* 打印欧拉角和EMG信号 - J-Link RTT输出 */
  if (debug_print_enabled) {
    print_euler_and_emg_data();
  }
}

/**
 * @brief 打印欧拉角和传感器数据到J-Link RTT
 * @param 无
 * @return 无
 */
void print_euler_and_emg_data(void) {
  LOGI("=== 传感器数据调试打印 ===\r\n");
  LOGI("加速度计(mg): AX=" LOG_FLOAT_PREC2_MARKER_FMT ", AY=" LOG_FLOAT_PREC2_MARKER_FMT ", AZ=" LOG_FLOAT_PREC2_MARKER_FMT "\r\n",
       LOG_FLOAT_PREC2(acceleration_mg[0]), LOG_FLOAT_PREC2(acceleration_mg[1]), LOG_FLOAT_PREC2(acceleration_mg[2]));
  LOGI("陀螺仪(mdps): GX=" LOG_FLOAT_PREC2_MARKER_FMT ", GY=" LOG_FLOAT_PREC2_MARKER_FMT ", GZ=" LOG_FLOAT_PREC2_MARKER_FMT "\r\n",
       LOG_FLOAT_PREC2(angular_rate_mdps[0]), LOG_FLOAT_PREC2(angular_rate_mdps[1]), LOG_FLOAT_PREC2(angular_rate_mdps[2]));
  LOGI("姿态角(°): Pitch=" LOG_FLOAT_PREC2_MARKER_FMT ", Roll=" LOG_FLOAT_PREC2_MARKER_FMT ", Yaw=" LOG_FLOAT_PREC2_MARKER_FMT "\r\n",
       LOG_FLOAT_PREC2(ol_lsm[0]), LOG_FLOAT_PREC2(ol_lsm[1]), LOG_FLOAT_PREC2(ol_lsm[2]));
  LOGI("EMG信号: %d\r\n", emg_num - reference_num);
}

/**
 * @brief 设置调试打印功能开关
 * @param enabled true=开启打印, false=关闭打印
 * @return 无
 */
void set_debug_print_enabled(bool enabled) {
  debug_print_enabled = enabled;
  if (enabled) {
    LOGI("DEBUG", "Debug printing enabled - 调试打印已开启");
  } else {
    LOGI("DEBUG", "Debug printing disabled - 调试打印已关闭");
  }
}
