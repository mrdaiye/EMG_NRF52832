/*
 * @Description: 简化的IMU代码 - 移除所有软件滤波，带零漂补偿
 * @version: v4.2
 * @Author: DaiYe
 * @Date: 2025-02-10 17:24:12
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-26 13:54:26
 */
#include "IMU.h"
#include "stdio.h"
#include <math.h>
#include <stdbool.h>

#define M_PI 3.14159265358979323846

extern float ol_lsm[3];

// 全局姿态角（单位：度）
static float pitch = 0.0f, roll = 0.0f, yaw = 0.0f;

// 零偏补偿变量
static float          gyro_bias_x = 0.0f, gyro_bias_y = 0.0f, gyro_bias_z = 0.0f;
static bool           bias_calibrated     = false;
static uint32_t       static_samples      = 0;
static const uint32_t CALIBRATION_SAMPLES = 100;  // 校准采样次数

// 单位转换常量
#define MG_TO_G          0.001f
#define MDPS_TO_DPS      0.001f
#define STATIC_THRESHOLD 25.0f  // 静止检测阈值(mg)
#define BIAS_UPDATE_RATE 0.01f  // 零偏更新率
#define DEBUG_INTERVAL   500    // 调试信息间隔

/**
 * @brief 检查设备是否静止
 */
static bool IMU_IsDeviceStatic(float ax, float ay, float az) {
  // 计算加速度向量长度
  float acc_magnitude     = sqrtf(ax * ax + ay * ay + az * az);
  // 检查是否接近1g（标准重力加速度，1000mg）
  float gravity_deviation = fabsf(acc_magnitude - 1000.0f);
  return (gravity_deviation < STATIC_THRESHOLD);
}

/**
 * @brief 更新陀螺仪零偏估计
 */
static void IMU_UpdateGyroBiasEstimation(float gx, float gy, float gz, float ax,
                                         float ay, float az) {
  // 检查设备是否静止
  if (IMU_IsDeviceStatic(ax, ay, az)) {
    static_samples++;

    // 使用指数移动平均更新零偏
    if (static_samples == 1) {
      // 第一次采样，直接赋值
      gyro_bias_x = gx;
      gyro_bias_y = gy;
      gyro_bias_z = gz;
    } else if (static_samples < CALIBRATION_SAMPLES) {
      // 前100次采样，平均更新零偏
      gyro_bias_x = (gyro_bias_x * (static_samples - 1) + gx) / static_samples;
      gyro_bias_y = (gyro_bias_y * (static_samples - 1) + gy) / static_samples;
      gyro_bias_z = (gyro_bias_z * (static_samples - 1) + gz) / static_samples;
    } else if (static_samples == CALIBRATION_SAMPLES) {
      // 校准完成
      bias_calibrated = true;
      printf("陀螺仪零偏校准完成: X=%.2f mdps, Y=%.2f mdps, Z=%.2f mdps\r\n",
             gyro_bias_x, gyro_bias_y, gyro_bias_z);
    }
  } else {
    // 运动时重置校准计数器
    if (static_samples > 0 && static_samples < CALIBRATION_SAMPLES) {
      printf("校准过程中检测到运动，重置校准\r\n");
    }
    static_samples  = 0;
    bias_calibrated = false;
  }
}

/**
 * @brief 应用零偏补偿
 */
static void IMU_ApplyGyroBiasCompensation(float* gx, float* gy, float* gz) {
  if (bias_calibrated) {
    // 应用零偏补偿
    *gx -= gyro_bias_x;
    *gy -= gyro_bias_y;
    *gz -= gyro_bias_z;
  }
}

/**
 * @brief 手动校准零偏
 */
void IMU_ManualCalibration(void) {
  printf("开始陀螺仪零偏手动校准，请保持设备静止...\r\n");
  bias_calibrated = false;
  static_samples  = 0;
  gyro_bias_x = gyro_bias_y = gyro_bias_z = 0.0f;
  printf("请在3秒内保持设备完全静止\r\n");
}

/**
 * @brief 简化的IMU姿态解算（移除所有滤波算法）
 * @param ax 加速度X轴（单位：mg）
 * @param ay 加速度Y轴（单位：mg）
 * @param az 加速度Z轴（单位：mg）
 * @param gx 角速度X轴（单位：mdps）
 * @param gy 角速度Y轴（单位：mdps）
 * @param gz 角速度Z轴（单位：mdps）
 * @param dt 采样时间间隔（单位：秒）
 */
void IMU_Updata(float ax, float ay, float az, float gx, float gy, float gz, float dt) {
  // 第一步：更新零偏估计（自动校准）
  IMU_UpdateGyroBiasEstimation(gx, gy, gz, ax, ay, az);

  // 第二步：应用零偏补偿
  IMU_ApplyGyroBiasCompensation(&gx, &gy, &gz);

  // 第三步：陀螺仪单位转换
  float gx_dps = gx * MDPS_TO_DPS;
  float gy_dps = gy * MDPS_TO_DPS;
  float gz_dps = gz * MDPS_TO_DPS;

  // 第四步：直接积分计算角度（无滤波）
  pitch += gx_dps * dt;
  roll += gy_dps * dt;
  yaw += gz_dps * dt;

  // 输出结果
  ol_lsm[0] = pitch;
  ol_lsm[1] = roll;
  ol_lsm[2] = yaw;

  // 调试信息输出
  static uint32_t debug_counter = 0;
  if (++debug_counter % DEBUG_INTERVAL == 0) {
    printf("姿态角 - Pitch: %.2f°, Roll: %.2f°, Yaw: %.2f°", pitch, roll, yaw);

    if (bias_calibrated) {
      printf(" [零偏补偿启用]");
    } else {
      printf(" [零偏校准中 %lu/%u]", (unsigned long)static_samples,
             (unsigned int)CALIBRATION_SAMPLES);
    }

    printf("\r\n原始陀螺仪数据 - X: %.2fmdps, Y: %.2fmdps, Z: %.2fmdps\r\n", gx, gy,
           gz);
    printf("原始加速度数据 - X: %.2fmg, Y: %.2fmg, Z: %.2fmg\r\n", ax, ay, az);

    if (bias_calibrated) {
      printf("零偏值 - X: %.2fmdps, Y: %.2fmdps, Z: %.2fmdps\r\n", gyro_bias_x,
             gyro_bias_y, gyro_bias_z);
    }
  }
}

// 保留接口兼容性但实际不执行任何操作
void IMU_FilterInit(void) {
  // 保持接口兼容性
}

bool IMU_IsStatic(float ax, float ay, float az) {
  // 保持接口兼容性
  return false;
}

void IMU_UpdateGyroBias(float gx, float gy, float gz, float ax, float ay, float az) {
  // 保持接口兼容性
}

void IMU_ApplyBiasCompensation(float* gx, float* gy, float* gz) {
  // 保持接口兼容性
}

float IMU_LowPassFilter(float current, float previous, float alpha) {
  // 保持接口兼容性
  return current;
}

void IMU_KalmanInit(void* kalman, int axis) {
  // 保持接口兼容性
}

float IMU_KalmanUpdate(void* kalman, float new_angle, float new_rate, float dt) {
  // 保持接口兼容性
  return new_angle;
}
