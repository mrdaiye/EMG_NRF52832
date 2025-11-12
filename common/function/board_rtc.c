/*
 * @Description: 
 * @version: 
 * @Author: DaiYe
 * @Date: 2024-12-06 09:41:27
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-04-27 17:44:50
 */
/*********************************************************************
 * INCLUDES
 */
#include <time.h>
#include "nrf_drv_rtc.h"
#include "nrf_drv_clock.h"
#include "nrfx_rtc.h"
#include "board_rtc.h"

struct tm   my_time;
static void rtcCallbackFunc(nrf_drv_rtc_int_type_t interruptType);

/*********************************************************************
 * GLOBAL VARIABLES
 */
volatile uint32_t g_timestamp = 1412800000;  // 时间戳

/*********************************************************************
 * LOCAL VARIABLES
 */
static const nrf_drv_rtc_t s_rtcHandle =
  NRF_DRV_RTC_INSTANCE(2);  // Declaring an instance of nrf_drv_rtc for RTC2.
static uint8_t s_timeCount1second = 0;

/*********************************************************************
 * PUBLIC FUNCTIONS
 */
/**
 @brief RTC时间的初始化函数
 @param 无
 @return 无
*/
void RTC_Init(void) {
  ret_code_t errCode;

  nrf_drv_rtc_config_t rtcConfig =
    NRF_DRV_RTC_DEFAULT_CONFIG;  // Initialize RTC instance
  // 31: 32768/(31+1) = 1024 计数为1024， 即1秒有1024个tick，每个tick为 1/1024 =
  // 0.9765ms
  config.prescaler = 31;
  errCode          = nrf_drv_rtc_init(&s_rtcHandle, &rtcConfig, rtcCallbackFunc);
  APP_ERROR_CHECK(errCode);

  nrf_drv_rtc_tick_enable(&s_rtcHandle, true);  // Enable tick event & interrupt
  nrf_drv_rtc_enable(&s_rtcHandle);             // Power on RTC instance
}

/**
 @brief 设置RTC时间
 @param timestampNow -[in] 当前时间戳
 @return 无
*/
void RTC_SetTime(uint32 timestampNow) {
  g_timestamp = timestampNow;
}

/**
 @brief 获取RTC时间
 @param 无
 @return 当前时间戳
*/
uint32 RTC_GetTime(void) {
  return g_timestamp;
}

/*********************************************************************
 * LOCAL FUNCTIONS
 */
/**
 @brief RTC计数回调函数
 @param interruptType - [in] 中断类型
 @return 无
*/
static void rtc_handler(nrf_drv_rtc_int_type_t int_type) {
  if (int_type == NRF_DRV_RTC_INT_TICK) {
    static uint16_t a = 0;
    a += 1000;
    if (a >= 1024) {
      a -= 1024;
      s_timestamp++;
    }
  }
}
uint32_t GetHourNow(void) {
  struct tm* pLocaclTime;
  pLocaclTime = localtime((time_t*)&g_timestamp);

  return pLocaclTime->tm_hour;
}

/****************************************************END OF
 * FILE****************************************************/
