/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-11-29 14:36:10
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-01-06 17:16:17
 */
#ifndef _BOARD_ADC_H_
#define _BOARD_ADC_H_

#include "app_timer.h"
#include "main.h"
#include "nrfx_saadc.h"
#include "board_adc.h"
#include "nrf.h"
#include "nrf_drv_saadc.h"
#include "nrf_drv_ppi.h"
#include "nrf_drv_timer.h"
#include "boards.h"
#include "nrf_delay.h"

#define ADC_CELL_ENLARGEMENT_FACTOR   0.2
#define ADC_REF_VOLTAGE_IN_MILLIVOLTS 600 /** 内部参考电压  **/
#define ADC_PRE_SCALING_COMPENSATION  6   /**增益：1/6**/
#define ADC_RES_12BIT                 4096 /**< Maximum digital value for 10-bit ADC conversion. */
// 电池电压
//  VP = (RESULT * REFERENCE / 2^12) * 6
#define ADC_RESULT_IN_MILLI_VOLTS(ADC_VALUE)                                           \
  ((((ADC_VALUE) * ADC_REF_VOLTAGE_IN_MILLIVOLTS) / ADC_RES_12BIT)                     \
   * ADC_PRE_SCALING_COMPENSATION * ADC_CELL_ENLARGEMENT_FACTOR)
// EMG采样
//  VP = (RESULT * REFERENCE / 2^12) * 6
#define ADC_REF_VOLTAGE_IN_MILLIVOLTS_EMG 600 /** 内部参考电压  **/
#define ADC_PRE_SCALING_COMPENSATION_EMG  6   /**增益：1/6**/
#define ADC_RES_EMG_12BIT                                                              \
  4096 /**< Maximum digital value for 10-bit ADC conversion.                           \
        */
#define ADC_RESULT_IN_MILLI_VOLTS_EMG(ADC_EMG_VALUE)                                   \
  ((((ADC_EMG_VALUE) * ADC_REF_VOLTAGE_IN_MILLIVOLTS_EMG) / ADC_RES_EMG_12BIT)         \
   * ADC_PRE_SCALING_COMPENSATION_EMG)

#define SAMPLES_IN_BUFFER 2

/*********************************************************************
 * API FUNCTIONS
 */
void  saadc_init(void);
void  ADC_Init(void);
void  ADC2_Init(void);
void  ADC_Read(void);
void  ADC_Enable(void);
void  ADC2_Enable(void);
void  ADC_Disable(void);
void  saadc_sampling_event_enable(void);
void  saadc_sampling_event_init(void);
void  ADC_Init(void);
// static void timers2_init(void);
void  adcCallbackFunc(nrf_drv_saadc_evt_t const* pEvent);  // emg
int   getEnvelop(int abs_emg);
float Filter(float input);
#endif /* _BOARD_ADC_H_ */
