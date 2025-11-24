/*
 * @Description: 简化的IMU代码 - 前几次数据归零校准（无Flash存储）
 * @version: v6.0
 * @Author: DaiYe
 * @Date: 2025-02-10 17:24:12
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-21 10:30:00
 */
#include "IMU.h"
#include "stdio.h"
#include <math.h>
#include <stdbool.h>
#include "nrf_log.h"

#define M_PI 3.14159265358979323846

extern float ol_lsm[3];

// 全局姿态角（单位：度）
static float pitch = 0.0f, roll = 0.0f, yaw = 0.0f;

// 零偏补偿变量
static float          gyro_bias_x = 0.0f, gyro_bias_y = 0.0f, gyro_bias_z = 0.0f;
static float          acc_bias_x = 0.0f, acc_bias_y = 0.0f, acc_bias_z = 0.0f;
static bool           bias_calibrated     = false;
static uint32_t       calibration_counter = 0;
static const uint32_t CALIBRATION_SAMPLES = 10;  // 前10次数据用于校准

// 单位转换常量
#define MG_TO_G          0.001f
#define MDPS_TO_DPS      0.001f
#define STATIC_THRESHOLD 20.0f  // 静止检测阈值(mg)，更严格
#define BIAS_UPDATE_RATE 0.01f  // 零偏更新率
#define DEBUG_INTERVAL   500    // 调试信息间隔

// 静态函数声明
static void IMU_MonitorAndAdjustBias(float gx, float gy, float gz, float ax, float ay,
                                     float az);

/**
 * @brief 检查设备是否静止（增强版）
 */
// 前几次数据校准模式下不再需要静止检测函数，已移除

/**
 * @brief 使用前几次采集数据进行零偏校准
 */
static void IMU_UpdateGyroBiasEstimation(float gx, float gy, float gz, float ax,
                                         float ay, float az) {
  // 仅在前几次数据时进行校准
  if (!bias_calibrated && calibration_counter < CALIBRATION_SAMPLES) {
    if (calibration_counter == 0) {
      // 第一次采样，初始化累计值
      gyro_bias_x = gx;
      gyro_bias_y = gy;
      gyro_bias_z = gz;
      acc_bias_x  = ax;
      acc_bias_y  = ay;
      acc_bias_z  = az;

      NRF_LOG_INFO("=== 开始前%d次数据校准 ===", CALIBRATION_SAMPLES);
    } else {
      // 累加后续采样数据
      gyro_bias_x += gx;
      gyro_bias_y += gy;
      gyro_bias_z += gz;
      acc_bias_x += ax;
      acc_bias_y += ay;
      acc_bias_z += az;
    }

    NRF_LOG_INFO("校准采样 %u/%u - 陀螺仪: %.2f, %.2f, %.2f mdps",
                 calibration_counter + 1, CALIBRATION_SAMPLES, gx, gy, gz);
    NRF_LOG_INFO("校准采样 %u/%u - 加速度计: %.2f, %.2f, %.2f mg",
                 calibration_counter + 1, CALIBRATION_SAMPLES, ax, ay, az);

    calibration_counter++;

    // 校准完成，计算平均值作为零偏
    if (calibration_counter == CALIBRATION_SAMPLES) {
      // 计算平均值作为零偏
      gyro_bias_x /= CALIBRATION_SAMPLES;
      gyro_bias_y /= CALIBRATION_SAMPLES;
      gyro_bias_z /= CALIBRATION_SAMPLES;

      // 加速度计零偏：对于X和Y轴，直接使用平均值；对于Z轴，考虑重力影响
      float avg_acc_z = acc_bias_z / CALIBRATION_SAMPLES;
      acc_bias_x /= CALIBRATION_SAMPLES;
      acc_bias_y /= CALIBRATION_SAMPLES;
      acc_bias_z = avg_acc_z - 1000.0f;  // Z轴减去1g的重力加速度

      bias_calibrated = true;
      NRF_LOG_INFO("=== 前几次数据校准完成 ===");
      NRF_LOG_INFO("陀螺仪零偏 - X: %.2f mdps, Y: %.2f mdps, Z: %.2f mdps", gyro_bias_x,
                   gyro_bias_y, gyro_bias_z);
      NRF_LOG_INFO("加速度计零偏 - X: %.2f mg, Y: %.2f mg, Z: %.2f mg", acc_bias_x,
                   acc_bias_y, acc_bias_z);
      NRF_LOG_INFO("校准采样次数: %lu次", (unsigned long)CALIBRATION_SAMPLES);
    }
  }
}

/**
 * @brief 应用陀螺仪零偏补偿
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
 * @brief 应用加速度计零偏补偿
 */
static void IMU_ApplyAccBiasCompensation(float* ax, float* ay, float* az) {
  if (bias_calibrated) {
    // 应用零偏补偿
    *ax -= acc_bias_x;
    *ay -= acc_bias_y;
    *az -= acc_bias_z;  // 补偿后Z轴应接近1000mg
  }
}

/**
 * @brief 初始化IMU系统（前几次数据归零校准模式）
 */
void IMU_InitWithFlashLoad(void) {
  NRF_LOG_INFO("=== 初始化IMU系统（前几次数据归零校准模式）===");

  // 重置所有校准相关变量
  bias_calibrated     = false;
  calibration_counter = 0;
  gyro_bias_x = gyro_bias_y = gyro_bias_z = 0.0f;
  acc_bias_x = acc_bias_y = acc_bias_z = 0.0f;

  // 重置姿态角
  pitch = roll = yaw = 0.0f;

  NRF_LOG_INFO("校准模式：使用前%d次采集数据进行校准", CALIBRATION_SAMPLES);
  NRF_LOG_INFO("校准原理：将前几次数据的平均值作为零偏，实现数据归零");
  NRF_LOG_INFO("校准过程：系统会自动收集前%d次数据并计算零偏", CALIBRATION_SAMPLES);
}

/**
 * @brief 强制清除校准数据（重新校准）
 */
void IMU_ForceClearCalibration(void) {
  NRF_LOG_INFO("=== 强制重新校准模式 ===");

  // 重置所有校准相关变量
  bias_calibrated     = false;
  calibration_counter = 0;
  gyro_bias_x = gyro_bias_y = gyro_bias_z = 0.0f;
  acc_bias_x = acc_bias_y = acc_bias_z = 0.0f;

  // 重置姿态角为0
  pitch = roll = yaw = 0.0f;

  NRF_LOG_INFO("校准数据已重置");
  NRF_LOG_INFO("将使用接下来的%d次采集数据进行重新校准", CALIBRATION_SAMPLES);
}

/**
 * @brief 手动校准零偏
 */
void IMU_ManualCalibration(void) {
  NRF_LOG_INFO("=== 手动校准模式启动 ===");
  bias_calibrated     = false;
  calibration_counter = 0;
  gyro_bias_x = gyro_bias_y = gyro_bias_z = 0.0f;
  acc_bias_x = acc_bias_y = acc_bias_z = 0.0f;
  pitch = roll = yaw = 0.0f;
  NRF_LOG_INFO("将使用接下来的%d次采集数据进行手动校准", CALIBRATION_SAMPLES);
}

/**
 * @brief 简化的IMU姿态解算（开机多组零漂校准模式）
 */
void IMU_Updata(float ax, float ay, float az, float gx, float gy, float gz, float dt) {
  // 第一步：更新零偏估计（开机多组数据校准）
  IMU_UpdateGyroBiasEstimation(gx, gy, gz, ax, ay, az);

  // 第二步：应用零偏补偿
  IMU_ApplyGyroBiasCompensation(&gx, &gy, &gz);
  IMU_ApplyAccBiasCompensation(&ax, &ay, &az);

  // 第三步：实时监控和调整零偏补偿
  IMU_MonitorAndAdjustBias(gx, gy, gz, ax, ay, az);

  // 第四步：陀螺仪单位转换
  float gx_dps = gx * MDPS_TO_DPS;
  float gy_dps = gy * MDPS_TO_DPS;
  float gz_dps = gz * MDPS_TO_DPS;

  // 第五步：直接积分计算角度（无滤波）
  pitch += gx_dps * dt;
  roll += gy_dps * dt;
  yaw += gz_dps * dt;

  // 立即输出结果到全局数组
  ol_lsm[0] = pitch;
  ol_lsm[1] = roll;
  ol_lsm[2] = yaw;

  // 首次调用时输出一次状态信息
  static bool first_call = true;
  if (first_call) {
    first_call = false;
    NRF_LOG_INFO("IMU_Updata函数首次调用");
    NRF_LOG_INFO("初始角度：PITCH=%.2f°, ROLL=%.2f°, YAW=%.2f°", pitch, roll, yaw);
    NRF_LOG_INFO("加速度数据：AX=%.2fmg, AY=%.2fmg, AZ=%.2fmg", ax, ay, az);
    NRF_LOG_INFO("陀螺仪数据：GX=%.2fmdps, GY=%.2fmdps, GZ=%.2fmdps", gx, gy, gz);
    NRF_LOG_INFO("采样时间间隔：dt=%.4fs", dt);
    NRF_LOG_INFO("校准模式：开机多组零漂校准（150次采样，无Flash存储）");
  }

  // 调试信息输出（减少频率以避免刷屏）
  static uint32_t debug_counter = 0;
  if (++debug_counter % 500 == 0) {
    NRF_LOG_INFO("姿态角 - Pitch: %.2f°, Roll: %.2f°, Yaw: %.2f°", pitch, roll, yaw);

    if (bias_calibrated) {
      NRF_LOG_INFO(" [零偏补偿启用]");
    } else {
      NRF_LOG_INFO(" [开机零偏校准中 %lu/%u]", (unsigned long)calibration_counter,
                   (unsigned int)CALIBRATION_SAMPLES);
    }

    // 计算补偿后的陀螺仪数据（用于显示）
    float compensated_gx = gx + gyro_bias_x;
    float compensated_gy = gy + gyro_bias_y;
    float compensated_gz = gz + gyro_bias_z;

    // 计算加速度单位转换后的数据（用于显示）
    float ax_g = ax * MG_TO_G;
    float ay_g = ay * MG_TO_G;
    float az_g = az * MG_TO_G;

    NRF_LOG_INFO("陀螺仪数据对比:");
    NRF_LOG_INFO("  原始数据  - X: %7.2fmdps, Y: %7.2fmdps, Z: %7.2fmdps", gx, gy, gz);
    NRF_LOG_INFO("  补偿后    - X: %7.2fmdps, Y: %7.2fmdps, Z: %7.2fmdps",
                 compensated_gx, compensated_gy, compensated_gz);

    NRF_LOG_INFO("加速度数据对比:");
    NRF_LOG_INFO("  原始数据  - X: %7.2fmg,   Y: %7.2fmg,   Z: %7.2fmg", ax, ay, az);
    NRF_LOG_INFO("  单位转换  - X: %7.3fg,   Y: %7.3fg,   Z: %7.3fg", ax_g, ay_g, az_g);

    if (bias_calibrated) {
      NRF_LOG_INFO("最终零偏值 - X: %.2f mdps, Y: %.2f mdps, Z: %.2f mdps", gyro_bias_x,
                   gyro_bias_y, gyro_bias_z);
    }
  }
}

/**
 * @brief 实时监控和调整零偏补偿（前几次数据校准模式下不进行动态调整）
 */
static void IMU_MonitorAndAdjustBias(float gx, float gy, float gz, float ax, float ay,
                                     float az) {
  // 前几次数据校准模式下，校准完成后不再进行动态调整
  // 保持接口兼容性，不做任何操作
}

/**
 * @brief Flash存储功能已禁用（保持接口兼容性）
 */
void IMU_SaveCalibrationToFlash(void) {
  NRF_LOG_WARNING("Flash存储功能已禁用，当前版本不支持Flash保存");
}

/**
 * @brief Flash加载功能已禁用（保持接口兼容性）
 */
void IMU_LoadCalibrationFromFlash(void) {
  NRF_LOG_WARNING("Flash存储功能已禁用，当前版本不支持Flash加载");
}

/**
 * @brief 保留接口兼容性但实际不执行任何操作
 */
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