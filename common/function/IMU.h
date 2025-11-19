/*
 * @Description: IMU滤波器头文件 - 零飘问题解决方案
 * @version: v2.0
 * @Author: DaiYe
 * @Date: 2025-02-10 17:24:28
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-04-17 16:20:00
 */
#ifndef __IMU_H__
#define __IMU_H__
#include "main.h"
#include "app_function.h"
#include "math.h"
#include <stdbool.h>

#define squa(Sq) (((float)Sq) * ((float)Sq))

// 姿态解算函数
void IMU_Updata(float ax, float ay, float az, float gx, float gy, float gz, float dt);

// 滤波器系统初始化
void IMU_FilterInit(void);

// 运动状态检测
bool IMU_IsStatic(float ax, float ay, float az);

// 陀螺仪零偏管理
void IMU_UpdateGyroBias(float gx, float gy, float gz, float ax, float ay, float az);
void IMU_ApplyBiasCompensation(float* gx, float* gy, float* gz);

// 基础滤波器
float IMU_LowPassFilter(float current, float previous, float alpha);

// 卡尔曼滤波器
void IMU_KalmanInit(void* kalman, int axis);
float IMU_KalmanUpdate(void* kalman, float new_angle, float new_rate, float dt);

// 零飘滤波器和偏置补偿结构体定义
typedef struct {
  float x, y, z;           // 当前零偏估计值
  float x_history[100], y_history[100], z_history[100];  // 历史数据用于零偏估计
  uint16_t history_count;  // 历史数据计数
  float motion_threshold;   // 运动检测阈值
  bool is_calibrating;      // 是否正在校准
  uint32_t static_time;     // 静止时间计数器
} gyro_bias_t;

#endif
