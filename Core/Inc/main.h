/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "math.h"
#include "stdio.h"
#include "string.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define KEY0_Pin GPIO_PIN_2
#define KEY0_GPIO_Port GPIOE
#define KEY1_Pin GPIO_PIN_3
#define KEY1_GPIO_Port GPIOE
#define KEY2_Pin GPIO_PIN_4
#define KEY2_GPIO_Port GPIOE
#define KEY3_Pin GPIO_PIN_5
#define KEY3_GPIO_Port GPIOE
#define KEY4_Pin GPIO_PIN_6
#define KEY4_GPIO_Port GPIOE
#define VBAT_Pin GPIO_PIN_0
#define VBAT_GPIO_Port GPIOC
#define VTEMP_Pin GPIO_PIN_1
#define VTEMP_GPIO_Port GPIOC
#define BEEP_Pin GPIO_PIN_1
#define BEEP_GPIO_Port GPIOA
#define FLASH_CS_Pin GPIO_PIN_4
#define FLASH_CS_GPIO_Port GPIOA
#define FLASH_SCK_Pin GPIO_PIN_5
#define FLASH_SCK_GPIO_Port GPIOA
#define FLASH_MISO_Pin GPIO_PIN_6
#define FLASH_MISO_GPIO_Port GPIOA
#define FLASH_MOSI_Pin GPIO_PIN_7
#define FLASH_MOSI_GPIO_Port GPIOA
#define Infrared0_Pin GPIO_PIN_7
#define Infrared0_GPIO_Port GPIOE
#define Infrared1_Pin GPIO_PIN_8
#define Infrared1_GPIO_Port GPIOE
#define Infrared2_Pin GPIO_PIN_9
#define Infrared2_GPIO_Port GPIOE
#define Infrared3_Pin GPIO_PIN_10
#define Infrared3_GPIO_Port GPIOE
#define Infrared4_Pin GPIO_PIN_11
#define Infrared4_GPIO_Port GPIOE
#define EEPROM_SCL_Pin GPIO_PIN_12
#define EEPROM_SCL_GPIO_Port GPIOE
#define EEPROM_SDA_Pin GPIO_PIN_13
#define EEPROM_SDA_GPIO_Port GPIOE
#define BLT_LINE_Pin GPIO_PIN_14
#define BLT_LINE_GPIO_Port GPIOE
#define BLT_EN_Pin GPIO_PIN_15
#define BLT_EN_GPIO_Port GPIOE
#define BLT_RXD_Pin GPIO_PIN_10
#define BLT_RXD_GPIO_Port GPIOB
#define BLT_TXD_Pin GPIO_PIN_11
#define BLT_TXD_GPIO_Port GPIOB
#define LCD_SDA_Pin GPIO_PIN_12
#define LCD_SDA_GPIO_Port GPIOB
#define LCD_D_C_Pin GPIO_PIN_13
#define LCD_D_C_GPIO_Port GPIOB
#define LCD_SCL_Pin GPIO_PIN_14
#define LCD_SCL_GPIO_Port GPIOB
#define LCD_CS_Pin GPIO_PIN_15
#define LCD_CS_GPIO_Port GPIOB
#define LCD_RESET_Pin GPIO_PIN_8
#define LCD_RESET_GPIO_Port GPIOD
#define LCD_LED_CTR_Pin GPIO_PIN_9
#define LCD_LED_CTR_GPIO_Port GPIOD
#define MT_DIN2_Pin GPIO_PIN_10
#define MT_DIN2_GPIO_Port GPIOD
#define MT_DIN1_Pin GPIO_PIN_11
#define MT_DIN1_GPIO_Port GPIOD
#define MT_CIN2_Pin GPIO_PIN_12
#define MT_CIN2_GPIO_Port GPIOD
#define MT_CIN1_Pin GPIO_PIN_13
#define MT_CIN1_GPIO_Port GPIOD
#define MT_BIN2_Pin GPIO_PIN_14
#define MT_BIN2_GPIO_Port GPIOD
#define MT_BIN1_Pin GPIO_PIN_15
#define MT_BIN1_GPIO_Port GPIOD
#define MT_PWMA_Pin GPIO_PIN_6
#define MT_PWMA_GPIO_Port GPIOC
#define MT_PWMB_Pin GPIO_PIN_7
#define MT_PWMB_GPIO_Port GPIOC
#define MT_PWMC_Pin GPIO_PIN_8
#define MT_PWMC_GPIO_Port GPIOC
#define MT_PWMD_Pin GPIO_PIN_9
#define MT_PWMD_GPIO_Port GPIOC
#define MT_AIN2_Pin GPIO_PIN_8
#define MT_AIN2_GPIO_Port GPIOA
#define MT_AIN1_Pin GPIO_PIN_15
#define MT_AIN1_GPIO_Port GPIOA
#define BMI_SCK_Pin GPIO_PIN_10
#define BMI_SCK_GPIO_Port GPIOC
#define BMI_MISO_Pin GPIO_PIN_11
#define BMI_MISO_GPIO_Port GPIOC
#define BMI_MOSI_Pin GPIO_PIN_12
#define BMI_MOSI_GPIO_Port GPIOC
#define MT_STBY_Pin GPIO_PIN_0
#define MT_STBY_GPIO_Port GPIOD
#define BMI_CS_ACC_Pin GPIO_PIN_1
#define BMI_CS_ACC_GPIO_Port GPIOD
#define BMI_CS_GRO_Pin GPIO_PIN_2
#define BMI_CS_GRO_GPIO_Port GPIOD
#define BMI_INT1_Pin GPIO_PIN_3
#define BMI_INT1_GPIO_Port GPIOD
#define BMI_INT2_Pin GPIO_PIN_4
#define BMI_INT2_GPIO_Port GPIOD
#define BMI_INT2_EXTI_IRQn EXTI4_IRQn
#define BMI_INT3_Pin GPIO_PIN_5
#define BMI_INT3_GPIO_Port GPIOD
#define BMI_INT3_EXTI_IRQn EXTI9_5_IRQn
#define MPU_INT_Pin GPIO_PIN_7
#define MPU_INT_GPIO_Port GPIOD
#define MPU_SCL_Pin GPIO_PIN_3
#define MPU_SCL_GPIO_Port GPIOB
#define MPU_SDA_Pin GPIO_PIN_4
#define MPU_SDA_GPIO_Port GPIOB
#define LED_R_Pin GPIO_PIN_5
#define LED_R_GPIO_Port GPIOB
#define LED_B_Pin GPIO_PIN_6
#define LED_B_GPIO_Port GPIOB
#define LED_G_Pin GPIO_PIN_7
#define LED_G_GPIO_Port GPIOB
#define BMI_TEMP_PWM_Pin GPIO_PIN_8
#define BMI_TEMP_PWM_GPIO_Port GPIOB
#define SG90_PWM_Pin GPIO_PIN_9
#define SG90_PWM_GPIO_Port GPIOB
#define SR04_TRIG_Pin GPIO_PIN_0
#define SR04_TRIG_GPIO_Port GPIOE
#define SR04_ECHO_Pin GPIO_PIN_1
#define SR04_ECHO_GPIO_Port GPIOE
#define SR04_ECHO_EXTI_IRQn EXTI1_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
