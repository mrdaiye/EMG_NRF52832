/*
 * @Description: 简化的IMU头文件 - v5.0 开机多组零漂校准（无Flash存储）
 * @version: v5.0
 * @Author: DaiYe
 * @Date: 2025-02-10 17:24:12
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-20 18:00:23
 */

#ifndef IMU_H
#define IMU_H

#include <stdbool.h>
#include <stdint.h>

// 核心更新函数
void IMU_Updata(float ax, float ay, float az, float gx, float gy, float gz, float dt);

// 初始化函数（开机多组零漂校准模式）
void IMU_InitWithFlashLoad(void);

// 零漂补偿相关函数
void IMU_ManualCalibration(void);
void IMU_SaveCalibrationToFlash(void);    // Flash功能已禁用，仅保持接口兼容性
void IMU_LoadCalibrationFromFlash(void);  // Flash功能已禁用，仅保持接口兼容性
void IMU_ForceClearCalibration(void);

// 保留接口兼容性但不在实现中使用
void  IMU_FilterInit(void);
bool  IMU_IsStatic(float ax, float ay, float az);
void  IMU_UpdateGyroBias(float gx, float gy, float gz, float ax, float ay, float az);
void  IMU_ApplyBiasCompensation(float* gx, float* gy, float* gz);
float IMU_LowPassFilter(float current, float previous, float alpha);
void  IMU_KalmanInit(void* kalman, int axis);
float IMU_KalmanUpdate(void* kalman, float new_angle, float new_rate, float dt);

#endif /* IMU_H */