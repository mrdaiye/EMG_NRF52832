/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include "bmi08x.h"
#include "bmi088.h"
#include "bmi088_stm32.h"
#include "control.h"
#include "attitude.h"
#include "log.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ZERO_RANGE 200
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
int count=0;
extern struct bmi08x_dev dev;
extern struct bmi08x_sensor_data user_accel_bmi088;
extern struct bmi08x_sensor_data user_gyro_bmi088;
extern int8_t rslt;
extern int init_flag;
extern struct bmi08x_int_cfg int_config;
extern int output;
extern struct IMU_Angle angle;
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for myTask02 */
osThreadId_t myTask02Handle;
const osThreadAttr_t myTask02_attributes = {
  .name = "myTask02",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal1,
};
/* Definitions for myTaskLow1 */
osThreadId_t myTaskLow1Handle;
const osThreadAttr_t myTaskLow1_attributes = {
  .name = "myTaskLow1",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myTaskLow2 */
osThreadId_t myTaskLow2Handle;
const osThreadAttr_t myTaskLow2_attributes = {
  .name = "myTaskLow2",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow1,
};
/* Definitions for myTask03 */
osThreadId_t myTask03Handle;
const osThreadAttr_t myTask03_attributes = {
  .name = "myTask03",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal2,
};
/* Definitions for myQueue01 */
osMessageQueueId_t myQueue01Handle;
const osMessageQueueAttr_t myQueue01_attributes = {
  .name = "myQueue01"
};
/* Definitions for myBinarySem01 */
osSemaphoreId_t myBinarySem01Handle;
const osSemaphoreAttr_t myBinarySem01_attributes = {
  .name = "myBinarySem01"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTaskLow1(void *argument);
void StartTaskLow2(void *argument);
void StartTask03(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of myBinarySem01 */
  myBinarySem01Handle = osSemaphoreNew(1, 1, &myBinarySem01_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of myQueue01 */
  myQueue01Handle = osMessageQueueNew (16, sizeof(uint16_t), &myQueue01_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of myTask02 */
  myTask02Handle = osThreadNew(StartTask02, NULL, &myTask02_attributes);

  /* creation of myTaskLow1 */
  myTaskLow1Handle = osThreadNew(StartTaskLow1, NULL, &myTaskLow1_attributes);

  /* creation of myTaskLow2 */
  myTaskLow2Handle = osThreadNew(StartTaskLow2, NULL, &myTaskLow2_attributes);

  /* creation of myTask03 */
  myTask03Handle = osThreadNew(StartTask03, NULL, &myTask03_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(100);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the myTask02 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */
	int8_t err=0;
	init_flag =1;//
  /* Infinite loop */
	for(;;)
	{
		if( osSemaphoreAcquire( myBinarySem01Handle, 100 ) == osOK )//
	//	if(init_flag==1)
			{
//				 init_flag=0;//
				 err=bmi088_get_synchronized_data(&user_accel_bmi088,&user_gyro_bmi088, &dev);
				 if(err!=BMI08X_OK)
						LOGD("bmi088 err \r\n");
				 else 
				 {
					  portDISABLE_INTERRUPTS();                 //关闭中断
						LOGD("acc'x=%d \r acc'y=%d \r acc'z=%d \r\r",user_accel_bmi088.x,user_accel_bmi088.y,user_accel_bmi088.z);
						LOGD("gro'x=%d \r gro'y=%d \r gro'z=%d \r\n",user_gyro_bmi088.x,user_gyro_bmi088.y,user_gyro_bmi088.z);
					  MahonyImuUpdate(user_gyro_bmi088.x,user_gyro_bmi088.y,user_gyro_bmi088.z,user_accel_bmi088.x,user_accel_bmi088.y,user_accel_bmi088.z,&angle);
						portENABLE_INTERRUPTS();                  // 打开中断
				 }
			}
		 osDelay(100);
	}
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTaskLow1 */
/**
* @brief Function implementing the myTaskLow1 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskLow1 */
void StartTaskLow1(void *argument)
{
  /* USER CODE BEGIN StartTaskLow1 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(100);
  }
  /* USER CODE END StartTaskLow1 */
}

/* USER CODE BEGIN Header_StartTaskLow2 */
/**
* @brief Function implementing the myTaskLow2 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskLow2 */
void StartTaskLow2(void *argument)
{
  /* USER CODE BEGIN StartTaskLow2 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(100);
  }
  /* USER CODE END StartTaskLow2 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the myTaskLow1 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  LcdInit();
	LcdTest();
	HAL_GPIO_WritePin(MT_STBY_GPIO_Port,MT_STBY_Pin,GPIO_PIN_SET);
  /* Infinite loop */
  for(;;)
  {
		Wzt_mec_run(output);
    osDelay(50);
  }
  /* USER CODE END StartTask03 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

