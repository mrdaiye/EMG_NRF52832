#include "board_adc.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "app_function.h"
#include <math.h>
#include "app_timer.h"
#include "main.h"
#include "nrfx_saadc.h"
#include "nrf.h"
#include "nrf_drv_saadc.h"
#include "nrf_drv_timer.h"
#include "boards.h"
#include "nrf_delay.h"
#include "nrf_drv_ppi.h"
#include "nrfx_ppi.h"

#define EMG_limit      800
#define CELL_limit     350
#define JUMP_THRESHOLD 5    // 跳变抑制阈值，当变化小于1时保持原值
#define EMA_ALPHA      0.2  // 指数移动平均系数
#define MAX_EMG_VALUE  200  // EMG数据最大值限制
#define MIN_EMG_VALUE  0    // EMG数据最小值限制

extern All_flag my_flag;
extern int16_t  cell_num;
extern int16_t  emg_num;

// #define ADC_TASK_TIMEOUT APP_TIMER_TICKS(100, 0)  // 定时器定时100ms
static const nrf_drv_timer_t m_timer1 = NRF_DRV_TIMER_INSTANCE(1);
static nrf_ppi_channel_t     m_ppi_channel;
// APP_TIMER_DEF(m_adc_task_timer_id);
/*ADC配置*/
#define SAMPLES_IN_BUFFER_adc 2  // 两个采集任务，都采集完成触发中断
nrf_saadc_value_t adc_buffer[2][SAMPLES_IN_BUFFER_adc];  // 双缓存

/*电池adc，emg数据缓存*/
// #define CACHE_NUM 5
static uint8_t adc_mode        = 0;
static int     last_emg_value  = 0;      // 上一次有效的EMG值
static bool    emg_initialized = false;  // EMA初始化标志

/*timer1*/
static void timer1_event_handler(nrf_timer_event_t event_type, void* p_context) {
}
/*********************************************************************
 * PUBLIC FUNCTIONS
 */
/**
 @brief ADC的初始化函数
 @param 无
 @return 无
*/
void ADC_Init(void) {
  ret_code_t             err_code;
  nrf_drv_saadc_config_t saadc_config = NRF_DRV_SAADC_DEFAULT_CONFIG;
  saadc_config.resolution             = NRF_SAADC_RESOLUTION_12BIT;
  err_code = nrf_drv_saadc_init(&saadc_config, adcCallbackFunc);
  APP_ERROR_CHECK(err_code);

  nrf_saadc_channel_config_t channel_config_4 =
    NRF_DRV_SAADC_DEFAULT_CHANNEL_CONFIG_SE(NRF_SAADC_INPUT_AIN4);
  channel_config_4.gain      = NRF_SAADC_GAIN1_6;
  channel_config_4.reference = NRF_SAADC_REFERENCE_INTERNAL;

  nrf_saadc_channel_config_t channel_config_7 =
    NRF_DRV_SAADC_DEFAULT_CHANNEL_CONFIG_SE(NRF_SAADC_INPUT_AIN7);
  channel_config_7.gain      = NRF_SAADC_GAIN1_6;
  channel_config_7.reference = NRF_SAADC_REFERENCE_INTERNAL;

  err_code = nrf_drv_saadc_channel_init(4, &channel_config_4);
  APP_ERROR_CHECK(err_code);

  err_code = nrf_drv_saadc_channel_init(7, &channel_config_7);
  APP_ERROR_CHECK(err_code);

  err_code = nrf_drv_saadc_buffer_convert(adc_buffer[0], SAMPLES_IN_BUFFER);
  APP_ERROR_CHECK(err_code);

  err_code = nrf_drv_saadc_buffer_convert(adc_buffer[1], SAMPLES_IN_BUFFER);
  APP_ERROR_CHECK(err_code);
  adc_mode = 1;
  LOGI("ADC_INIT SUCCESS\r\n");
}

/*********************************************************************
 * PUBLIC FUNCTIONS
 */
/**
 @brief ADC的初始化函数
 @param 无
 @return 无
*/
void ADC2_Init(void) {
  ret_code_t             err_code;
  nrf_drv_saadc_config_t saadc_config = NRF_DRV_SAADC_DEFAULT_CONFIG;
  saadc_config.resolution             = NRF_SAADC_RESOLUTION_12BIT;
  err_code = nrf_drv_saadc_init(&saadc_config, adcCallbackFunc);
  APP_ERROR_CHECK(err_code);

  nrf_saadc_channel_config_t channel_config_4 =
    NRF_DRV_SAADC_DEFAULT_CHANNEL_CONFIG_SE(NRF_SAADC_INPUT_AIN4);
  channel_config_4.gain      = NRF_SAADC_GAIN1_6;
  channel_config_4.reference = NRF_SAADC_REFERENCE_INTERNAL;

  err_code = nrf_drv_saadc_channel_init(4, &channel_config_4);
  APP_ERROR_CHECK(err_code);

  err_code = nrf_drv_saadc_buffer_convert(adc_buffer[0], SAMPLES_IN_BUFFER);
  APP_ERROR_CHECK(err_code);

  err_code = nrf_drv_saadc_buffer_convert(adc_buffer[1], SAMPLES_IN_BUFFER);
  APP_ERROR_CHECK(err_code);
  adc_mode = 0;
  LOGI("ADC2_INIT SUCCESS\r\n");
}

void PPI_CONFIG(void) {
  ret_code_t err_code;
  err_code = nrf_drv_ppi_init();
  APP_ERROR_CHECK(err_code);
  err_code = nrf_drv_ppi_channel_alloc(&m_ppi_channel);
  APP_ERROR_CHECK(err_code);
  uint32_t timer_compare_event_addr =
    nrf_drv_timer_compare_event_address_get(&m_timer1, NRF_TIMER_CC_CHANNEL0);
  uint32_t saadc_sample_task_addr = nrf_drv_saadc_sample_task_get();
  err_code = nrf_drv_ppi_channel_assign(m_ppi_channel, timer_compare_event_addr,
                                        saadc_sample_task_addr);
  APP_ERROR_CHECK(err_code);
  err_code = nrf_drv_ppi_channel_enable(m_ppi_channel);
  APP_ERROR_CHECK(err_code);
}

static void timer1_init(void) {
  uint32_t               time_ms    = 10;
  uint32_t               time_ticks = 0;
  uint32_t               err_code   = NRF_SUCCESS;
  nrf_drv_timer_config_t timer_cfg  = NRF_DRV_TIMER_DEFAULT_CONFIG;
  timer_cfg.frequency               = NRF_TIMER_FREQ_250kHz;
  err_code = nrf_drv_timer_init(&m_timer1, &timer_cfg, timer1_event_handler);
  APP_ERROR_CHECK(err_code);
  time_ticks = nrf_drv_timer_ms_to_ticks(&m_timer1, time_ms);
  nrf_drv_timer_extended_compare(&m_timer1, NRF_TIMER_CC_CHANNEL0, time_ticks,
                                 NRF_TIMER_SHORT_COMPARE0_CLEAR_MASK, true);
}

void saadc_init(void) {
  ADC_Init();
  PPI_CONFIG();
  timer1_init();
  ADC_Disable();
  ADC2_Enable();
}
/**
 @brief ADC读取
 @param 无
 @return 结果在回调函数的缓冲区中
*/
void ADC_Read(void) {
  ret_code_t errCode;
  errCode = nrf_drv_saadc_sample();
  APP_ERROR_CHECK(errCode);
}

/**
 @brief 开启ADC，与初始化没有区别，为了与Disable成对出现
 @param 无
 @return 无
*/
void ADC_Enable(void) {
  ADC_Init();
  nrf_drv_timer_disable(&m_timer1);
  nrf_drv_timer_enable(&m_timer1);  // 到这里使能了定时器
}
/**
 @brief 开启ADC，与初始化没有区别，为了与Disable成对出现
 @param 无
 @return 无
*/
void ADC2_Enable(void) {
  ADC2_Init();
  nrf_drv_timer_disable(&m_timer1);
  nrf_drv_timer_enable(&m_timer1);  // 到这里使能了定时器
}

/**
 @brief 禁用ADC
 @param 无
 @return 无
*/
void ADC_Disable(void) {
  nrfx_saadc_uninit();
  nrf_drv_timer_disable(&m_timer1);
}

/*********************************************************************
 * LOCAL FUNCTIONS
 */
/**
 @brief ADC中断处理回调函数
 @param 无
 @return 无
*/
void adcCallbackFunc(nrf_drv_saadc_evt_t const* pEvent) {
  if (pEvent->type == NRF_DRV_SAADC_EVT_DONE)  // 采样完成
  {
    // static uint8_t num = 0;
    ret_code_t err_code;
    // 设置好缓存，为下次转换缓冲做准备，并且把导入到缓冲的值提取出来
    err_code =
      nrf_drv_saadc_buffer_convert(pEvent->data.done.p_buffer, SAMPLES_IN_BUFFER);
    APP_ERROR_CHECK(err_code);
    if (adc_mode) {
      uint16_t A1 = pEvent->data.done.p_buffer[1];
      // 检查ADC原始值是否在正常范围内（12位ADC的范围是0-4095）
      if (A1 <= 4095) {  // 检查是否超出范围，数据溢出
        A1               = ADC_RESULT_IN_MILLI_VOLTS_EMG(A1);
        float EMGSignal  = Filter((float)A1);
        int   EMGEnvelop = getEnvelop(fabs(EMGSignal));
        if (EMGEnvelop >= EMG_limit)  // 是否佩戴正确
          my_flag.EMG_error = 1;      // 异常标志位，不更新数据值。。。
        ///*******传感器可能异常，需要等待15秒（振荡恢复时间），稳定。********/
        else {  // 否则正常更新数据值
          my_flag.EMG_error = 0;
          emg_num           = EMGEnvelop;
        }
      }
      // 如果A1超出范围，不更新emg_num，保持原有值
    }
    uint16_t A0 = pEvent->data.done.p_buffer[0];  // 电池电压采集
    // 检查ADC原始值是否在正常范围内
    if (A0 <= 4095) {  // 检查是否超出范围，数据溢出
      A0 = ADC_RESULT_IN_MILLI_VOLTS(A0);
      if (A0 <= CELL_limit)
        my_flag.Cell_error = 1;
      else
        my_flag.Cell_error = 0;
      cell_num = A0;
    }
    // 使用正确的缓冲区大小常量来清空数据
    memset(pEvent->data.done.p_buffer, 0x00,
           sizeof(nrf_saadc_value_t) * SAMPLES_IN_BUFFER);
  }
}

/*********************************************************************
 * LOCAL FUNCTIONS
 */
// 包络检测: 增强版 - 添加跳变抑制和数据有效性判断
int getEnvelop(int abs_emg) {
#define BUFFER_SIZE 128                       // 窗口大小
  static int   circular_buffer[BUFFER_SIZE];  // 环形数组
  static int   data_index, sum;
  // 增强的平滑滤波器参数 - 从8点增加到16点
  static int   smooth_buffer[16];  // 16点平滑窗口
  static int   smooth_index = 0;
  static int   smooth_sum   = 0;
  // 指数移动平均(EMA)滤波器参数
  static float ema_value    = 0;
  static bool  ema_init     = false;

  // 数据有效性判断 - 排除异常值
  if (abs_emg < MIN_EMG_VALUE) {
    abs_emg = MIN_EMG_VALUE;
  }
  if (abs_emg > MAX_EMG_VALUE) {
    abs_emg = MAX_EMG_VALUE;
  }

  // 更新环形缓冲区
  sum -= circular_buffer[data_index];
  sum += abs_emg;
  circular_buffer[data_index] = abs_emg;
  data_index                  = (data_index + 1) % BUFFER_SIZE;

  int raw_envelop = (sum / BUFFER_SIZE) * 2;

  // 应用增强的移动平均平滑滤波器(16点)
  smooth_sum -= smooth_buffer[smooth_index];
  smooth_sum += raw_envelop;
  smooth_buffer[smooth_index] = raw_envelop;
  smooth_index                = (smooth_index + 1) % 16;

  int smoothed_envelop = smooth_sum / 16;

  // 应用指数移动平均(EMA)滤波 - 进一步平滑
  if (!ema_init) {
    ema_value = smoothed_envelop;
    ema_init  = true;
  } else {
    ema_value = EMA_ALPHA * smoothed_envelop + (1 - EMA_ALPHA) * ema_value;
  }

  int ema_result = (int)(ema_value + 0.5f);

  // 跳变抑制机制 - 当变化小于阈值时保持原值
  if (!emg_initialized) {
    last_emg_value  = ema_result;
    emg_initialized = true;
    return ema_result;
  }

  int diff = ema_result - last_emg_value;
  if (abs(diff) < JUMP_THRESHOLD) {
    // 变化小于阈值，保持原值
    return last_emg_value;
  } else {
    // 更新当前值
    last_emg_value = ema_result;
    return ema_result;
  }
}

/**************************** 滤波 由软件生成 ************************************/
// >>> Butterworth IIR Digital Filter: bandpass
// 	Sampling Rate:500.0 Hz ,Frequency:[70.0, 110.0] Hz
// 	Order: 4.0 ,implemented as second-order sections (biquads)
float Filter(float input) {
  float output = input;
  {
    static float z1, z2;  // filter section state
    float        x = output - (-0.55195385 * z1) - (0.60461714 * z2);
    output         = 0.00223489 * x + (0.00446978 * z1) + (0.00223489 * z2);
    z2             = z1;
    z1             = x;
  }

  {
    static float z1, z2;  // filter section state
    float        x = output - (-0.86036562 * z1) - (0.63511954 * z2);
    output         = 1.00000000 * x + (2.00000000 * z1) + (1.00000000 * z2);
    z2             = z1;
    z1             = x;
  }

  {
    static float z1, z2;  // filter section state
    float        x = output - (-0.37367240 * z1) - (0.81248708 * z2);
    output         = 1.00000000 * x + (-2.00000000 * z1) + (1.00000000 * z2);
    z2             = z1;
    z1             = x;
  }

  {
    static float z1, z2;  // filter section state
    float        x = output - (-1.15601175 * z1) - (0.84761589 * z2);
    output         = 1.00000000 * x + (-2.00000000 * z1) + (1.00000000 * z2);
    z2             = z1;
    z1             = x;
  }

  return output;
}
/****************************************************END OF
 * FILE****************************************************/
