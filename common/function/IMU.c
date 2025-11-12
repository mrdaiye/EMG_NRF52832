/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2025-02-10 17:24:12
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-04-17 10:47:00
 */
#include "IMU.h"
#include "stdio.h"
#include <math.h>

#define M_PI 3.14159265358979323846

extern float ol_lsm[3];
// 全局姿态角（单位：度）
float        pitch = 0.0f, roll = 0.0f, yaw = 0.0f;

#define COMPLEMENTARY_COEFF 0.98f  // 互补滤波系数
#define MG_TO_G             0.001f
#define MDPS_TO_DPS         0.001f

/**
 * @brief 使用加速度计和陀螺仪数据进行姿态解算
 * @param ax 加速度X轴（单位：mg）
 * @param ay 加速度Y轴（单位：mg）
 * @param az 加速度Z轴（单位：mg）
 * @param gx 角速度X轴（单位：mdps）
 * @param gy 角速度Y轴（单位：mdps）
 * @param gz 角速度Z轴（单位：mdps）
 * @param dt 采样时间间隔（单位：秒）
 */
void IMU_Updata(float ax, float ay, float az, float gx, float gy, float gz, float dt) {
  // 单位转换
  float ax_g = ax * MG_TO_G;
  float ay_g = ay * MG_TO_G;
  float az_g = az * MG_TO_G;

  float gx_dps = gx * MDPS_TO_DPS;
  float gy_dps = gy * MDPS_TO_DPS;
  float gz_dps = gz * MDPS_TO_DPS;

  // 用陀螺仪积分计算角度
  float gyro_pitch = pitch + gx_dps * dt;
  float gyro_roll  = roll + gy_dps * dt;
  float gyro_yaw   = yaw + gz_dps * dt;

  // 使用加速度计算倾角
  float acc_pitch = atan2f(ay_g, sqrtf(ax_g * ax_g + az_g * az_g)) * 180.0f / M_PI;
  float acc_roll  = atan2f(-ax_g, az_g) * 180.0f / M_PI;

  // 互补滤波融合
  pitch = COMPLEMENTARY_COEFF * gyro_pitch + (1.0f - COMPLEMENTARY_COEFF) * acc_pitch;
  roll  = COMPLEMENTARY_COEFF * gyro_roll + (1.0f - COMPLEMENTARY_COEFF) * acc_roll;
  yaw   = gyro_yaw;  // 无磁力计时 yaw 会逐渐漂移

  // 更新姿态数组
  ol_lsm[0] = pitch;
  ol_lsm[1] = roll;
  ol_lsm[2] = yaw;
}
