/*
 * @Description: 简化的IMU头文件 - v4.2 带零漂补偿
 * @version: v4.2
 * @Author: DaiYe
 * @Date: 2025-02-10 17:24:12
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-26 13:54:26
 */

#ifndef IMU_H
#define IMU_H

#include <stdbool.h>
#include <stdint.h>

// 核心更新函数
void IMU_Updata(float ax, float ay, float az, float gx, float gy, float gz, float dt);

// 零漂补偿相关函数
void IMU_ManualCalibration(void);

// 保留接口兼容性但不在实现中使用
void IMU_FilterInit(void);
bool IMU_IsStatic(float ax, float ay, float az);
void IMU_UpdateGyroBias(float gx, float gy, float gz, float ax, float ay, float az);
void IMU_ApplyBiasCompensation(float* gx, float* gy, float* gz);
float IMU_LowPassFilter(float current, float previous, float alpha);
void IMU_KalmanInit(void* kalman, int axis);
float IMU_KalmanUpdate(void* kalman, float new_angle, float new_rate, float dt);

#endif /* IMU_H */
