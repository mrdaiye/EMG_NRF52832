/*
 * @Description: 改进的IMU滤波器代码，解决零飘问题 - 最终优化版
 * @version: v3.0
 * @Author: DaiYe
 * @Date: 2025-02-10 17:24:12
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-11-19 16:53:53
 */
#include "IMU.h"
#include "stdio.h"
#include <math.h>
#include <stdbool.h>

#define M_PI 3.14159265358979323846

extern float ol_lsm[3];
// 全局姿态角（单位：度）
float        pitch = 0.0f, roll = 0.0f, yaw = 0.0f;

// ==================== 零飘滤波器和偏置补偿 ====================

// 互补滤波系数（进一步降低以减少飘逸）
#define COMPLEMENTARY_COEFF 0.70f  // 更保守的融合系数，降低对陀螺仪的依赖

// 单位转换
#define MG_TO_G     0.001f
#define MDPS_TO_DPS 0.001f

// 运动检测阈值（mg，降低以更敏感检测运动）
#define MOTION_THRESHOLD 25.0f

// 静止检测时间（采样周期为单位）
#define STATIC_TIME_THRESHOLD 400

// 零偏估计的全局变量
static gyro_bias_t gyro_bias = { .x                = 0.0f,
                                 .y                = 0.0f,
                                 .z                = 0.0f,
                                 .history_count    = 0,
                                 .motion_threshold = MOTION_THRESHOLD,
                                 .is_calibrating   = false,
                                 .static_time      = 0 };

// 漂移检测和自动校正变量
static float drift_history[3][50] = { 0 };  // 存储历史角度用于漂移检测
static int   drift_index          = 0;
// static bool drift_detected = false;
// static float last_correction_time = 0.0f;

/**
 * @brief 检查设备是否静止
 * @param ax, ay, az 加速度数据
 * @return true-静止, false-运动
 */
bool IMU_IsStatic(float ax, float ay, float az) {
  // 计算加速度向量长度
  float acc_magnitude     = sqrtf(ax * ax + ay * ay + az * az);
  // 检查是否接近1g（标准重力加速度）
  float gravity_deviation = fabsf(acc_magnitude - 1000.0f);  // 1000mg = 1g

  return (gravity_deviation < MOTION_THRESHOLD);
}

/**
 * @brief 检测角度漂移
 * @param pitch 当前pitch角
 * @param roll 当前roll角
 * @param yaw 当前yaw角
 * @param dt 时间间隔
 * @return true-检测到漂移，false-正常
 */
bool IMU_DetectDrift(float pitch, float roll, float yaw, float dt) {
  // 存储当前角度到历史记录
  drift_history[0][drift_index] = pitch;
  drift_history[1][drift_index] = roll;
  drift_history[2][drift_index] = yaw;
  drift_index                   = (drift_index + 1) % 50;

  // 每2秒检查一次漂移（假设采样率约25Hz）
  static int check_counter = 0;
  if (++check_counter < 50) {
    return false;
  }
  check_counter = 0;

  // 计算50个采样周期内的角度变化
  float pitch_change =
    drift_history[0][drift_index] - drift_history[0][(drift_index + 40) % 50];
  float roll_change =
    drift_history[1][drift_index] - drift_history[1][(drift_index + 40) % 50];
  float yaw_change =
    drift_history[2][drift_index] - drift_history[2][(drift_index + 40) % 50];

  // 如果角度变化超过阈值，认为有漂移
  float drift_threshold = 0.3f;  // 0.3度/2秒，更严格的阈值
  if (fabs(pitch_change) > drift_threshold || fabs(roll_change) > drift_threshold
      || fabs(yaw_change) > drift_threshold) {
    printf("检测到角度漂移: Pitch变化%.2f°, Roll变化%.2f°, Yaw变化%.2f°\r\n",
           pitch_change, roll_change, yaw_change);
    return true;
  }

  return false;
}

/**
 * @brief 更新陀螺仪零偏估计
 * @param gx, gy, gz 陀螺仪原始数据
 * @param ax, ay, az 加速度数据
 */
void IMU_UpdateGyroBias(float gx, float gy, float gz, float ax, float ay, float az) {
  // 检查设备是否静止
  bool is_static = IMU_IsStatic(ax, ay, az);

  if (is_static) {
    gyro_bias.static_time++;

    // 如果静止时间足够长，开始零偏校准
    if (gyro_bias.static_time > STATIC_TIME_THRESHOLD) {
      // 将当前陀螺仪数据添加到历史记录
      if (gyro_bias.history_count < 100) {
        gyro_bias.x_history[gyro_bias.history_count] = gx;
        gyro_bias.y_history[gyro_bias.history_count] = gy;
        gyro_bias.z_history[gyro_bias.history_count] = gz;
        gyro_bias.history_count++;

        // 计算累积平均值
        float sum_x = 0.0f, sum_y = 0.0f, sum_z = 0.0f;
        for (int i = 0; i < gyro_bias.history_count; i++) {
          sum_x += gyro_bias.x_history[i];
          sum_y += gyro_bias.y_history[i];
          sum_z += gyro_bias.z_history[i];
        }

        gyro_bias.x = sum_x / gyro_bias.history_count;
        gyro_bias.y = sum_y / gyro_bias.history_count;
        gyro_bias.z = sum_z / gyro_bias.history_count;

        // 打印校准进度
        if (gyro_bias.history_count % 20 == 0) {
          printf("校准进度: %d/100, 零偏: X=%.2fmdps, Y=%.2fmdps, Z=%.2fmdps\r\n",
                 gyro_bias.history_count, gyro_bias.x, gyro_bias.y, gyro_bias.z);
        }
      }
    }
  } else {
    // 检测到运动，重置静止计数器
    gyro_bias.static_time = 0;

    // 如果在校准过程中检测到运动，清除历史数据
    if (gyro_bias.history_count > 0 && gyro_bias.history_count < 100) {
      gyro_bias.history_count = 0;
      printf("校准中断，检测到运动\r\n");
    }
  }
}

/**
 * @brief 应用零偏补偿
 * @param gx, gy, gz 原始陀螺仪数据
 * @param bias_x, bias_y, bias_z 零偏值
 * @return 补偿后的陀螺仪数据
 */
void IMU_ApplyBiasCompensation(float* gx, float* gy, float* gz) {
  *gx -= gyro_bias.x;
  *gy -= gyro_bias.y;
  *gz -= gyro_bias.z;
}

/**
 * @brief 低通滤波器实现
 * @param current 当前值
 * @param previous 上一时刻值
 * @param alpha 滤波系数 (0-1，越大滤波效果越强)
 * @return 滤波后的值
 */
float IMU_LowPassFilter(float current, float previous, float alpha) {
  return alpha * previous + (1.0f - alpha) * current;
}

/**
 * @brief 扩展卡尔曼滤波器结构体
 */
typedef struct {
  float angle;      // 估计角度
  float bias;       // 陀螺仪偏置估计
  float rate;       // 测量角速度
  float P[2][2];    // 误差协方差矩阵
  float K[2];       // 卡尔曼增益
  float Q_angle;    // 角度过程噪声
  float Q_bias;     // 偏置过程噪声
  float R_measure;  // 测量噪声方差
} kalman_t;

/**
 * @brief 初始化卡尔曼滤波器
 * @param kalman 滤波器结构体指针
 * @param axis 指定轴 (0=Pitch, 1=Roll, 2=Yaw)
 */
void IMU_KalmanInit(void* kalman, int axis) {
  kalman_t* k = (kalman_t*)kalman;
  k->angle    = 0.0f;
  k->bias     = 0.0f;
  k->rate     = 0.0f;
  k->P[0][0]  = 0.0f;
  k->P[0][1]  = 0.0f;
  k->P[1][0]  = 0.0f;
  k->P[1][1]  = 0.0f;

  // 根据轴选择不同的参数配置
  if (axis == 0) {            // Pitch轴 - 最保守的参数
    k->Q_angle   = 0.00005f;  // 极低的角度过程噪声
    k->Q_bias    = 0.0005f;   // 更低的偏置噪声
    k->R_measure = 0.15f;     // 更高的测量噪声方差，对加速度计更信任
  } else if (axis == 1) {     // Roll轴
    k->Q_angle   = 0.0001f;
    k->Q_bias    = 0.001f;
    k->R_measure = 0.08f;
  } else {  // Yaw轴
    k->Q_angle   = 0.0002f;
    k->Q_bias    = 0.002f;
    k->R_measure = 0.05f;
  }
}

/**
 * @brief 卡尔曼滤波器更新
 * @param kalman 滤波器结构体指针
 * @param new_angle 新的角度测量值
 * @param new_rate 新的角速度测量值
 * @param dt 时间步长
 * @return 滤波后的角度
 */
float IMU_KalmanUpdate(void* kalman, float new_angle, float new_rate, float dt) {
  kalman_t* k = (kalman_t*)kalman;

  // 预测步骤
  k->rate = new_rate - k->bias;
  k->angle += dt * k->rate;

  // 更新误差协方差矩阵
  k->P[0][0] += dt * (dt * k->P[1][1] - k->P[0][1] - k->P[1][0] + k->Q_angle);
  k->P[0][1] -= dt * k->P[1][1];
  k->P[1][0] -= dt * k->P[1][1];
  k->P[1][1] += k->Q_bias * dt;

  // 更新步骤
  float S = k->P[0][0] + k->R_measure;
  k->K[0] = k->P[0][0] / S;
  k->K[1] = k->P[1][0] / S;

  float y = new_angle - k->angle;
  k->angle += k->K[0] * y;
  k->bias += k->K[1] * y;

  k->P[0][0] -= k->K[0] * k->P[0][0];
  k->P[0][1] -= k->K[0] * k->P[0][1];
  k->P[1][0] -= k->K[1] * k->P[0][0];
  k->P[1][1] -= k->K[1] * k->P[0][1];

  return k->angle;
}

// 卡尔曼滤波器实例
static kalman_t pitch_kalman = { 0 }, roll_kalman = { 0 }, yaw_kalman = { 0 };

/**
 * @brief 初始化IMU滤波器系统
 */
void IMU_FilterInit(void) {
  // 为每个轴使用不同的卡尔曼滤波器参数
  IMU_KalmanInit(&pitch_kalman, 0);  // Pitch轴使用最保守参数
  IMU_KalmanInit(&roll_kalman, 1);   // Roll轴使用标准参数
  IMU_KalmanInit(&yaw_kalman, 2);    // Yaw轴使用相对宽松参数

  // 重置零偏校准状态
  gyro_bias.history_count = 0;
  gyro_bias.static_time   = 0;
  gyro_bias.x = gyro_bias.y = gyro_bias.z = 0.0f;

  // 重置漂移检测变量
  for (int i = 0; i < 50; i++) {
    drift_history[0][i] = drift_history[1][i] = drift_history[2][i] = 0.0f;
  }
  drift_index = 0;

  printf("IMU滤波器系统初始化完成 - 最终优化版\r\n");
}

/**
 * @brief 改进的IMU姿态解算（包含多种零飘滤波器）
 * @param ax 加速度X轴（单位：mg）
 * @param ay 加速度Y轴（单位：mg）
 * @param az 加速度Z轴（单位：mg）
 * @param gx 角速度X轴（单位：mdps）
 * @param gy 角速度Y轴（单位：mdps）
 * @param gz 角速度Z轴（单位：mdps）
 * @param dt 采样时间间隔（单位：秒）
 */
void IMU_Updata(float ax, float ay, float az, float gx, float gy, float gz, float dt) {
  // ===== 第一步：陀螺仪零偏更新和补偿 =====
  IMU_UpdateGyroBias(gx, gy, gz, ax, ay, az);
  IMU_ApplyBiasCompensation(&gx, &gy, &gz);

  // ===== 第二步：单位转换 =====
  float ax_g = ax * MG_TO_G;
  float ay_g = ay * MG_TO_G;
  float az_g = az * MG_TO_G;

  float gx_dps = gx * MDPS_TO_DPS;
  float gy_dps = gy * MDPS_TO_DPS;
  float gz_dps = gz * MDPS_TO_DPS;

  // ===== 第三步：计算加速度计倾角 =====
  float acc_pitch = atan2f(ay_g, sqrtf(ax_g * ax_g + az_g * az_g)) * 180.0f / M_PI;
  float acc_roll  = atan2f(-ax_g, az_g) * 180.0f / M_PI;

  // ===== 第四步：陀螺仪积分计算角度 =====
  static float last_pitch = 0.0f, last_roll = 0.0f, last_yaw = 0.0f;

  float gyro_pitch = last_pitch + gx_dps * dt;
  float gyro_roll  = last_roll + gy_dps * dt;
  float gyro_yaw   = last_yaw + gz_dps * dt;

  // ===== 第五步：增强的低通滤波器平滑 =====
  static float filtered_gyro_pitch = 0.0f, filtered_gyro_roll = 0.0f,
               filtered_gyro_yaw  = 0.0f;
  static float filtered_acc_pitch = 0.0f, filtered_acc_roll = 0.0f;

  // Pitch轴：极强低通滤波以减少陀螺仪漂移
  filtered_gyro_pitch =
    IMU_LowPassFilter(gyro_pitch, filtered_gyro_pitch, 0.998f);  // 极强滤波
  filtered_acc_pitch =
    IMU_LowPassFilter(acc_pitch, filtered_acc_pitch, 0.999f);  // 极强滤波

  // Roll轴：标准低通滤波
  filtered_gyro_roll = IMU_LowPassFilter(gyro_roll, filtered_gyro_roll, 0.992f);
  filtered_acc_roll  = IMU_LowPassFilter(acc_roll, filtered_acc_roll, 0.996f);

  // Yaw轴：较强滤波
  filtered_gyro_yaw = IMU_LowPassFilter(gyro_yaw, filtered_gyro_yaw, 0.997f);

  // ===== 第六步：更保守的互补滤波融合 =====
  // Pitch轴：更信任加速度计（更低的陀螺仪权重），减少累积漂移
  float pitch_complementary_coeff = 0.60f;  // 陀螺仪权重60%，加速度计40%
  float raw_pitch                 = pitch_complementary_coeff * filtered_gyro_pitch
                    + (1.0f - pitch_complementary_coeff) * filtered_acc_pitch;

  // Roll轴：标准互补滤波
  float raw_roll = COMPLEMENTARY_COEFF * filtered_gyro_roll
                   + (1.0f - COMPLEMENTARY_COEFF) * filtered_acc_roll;
  float raw_yaw = filtered_gyro_yaw;

  // ===== 第七步：卡尔曼滤波器最终滤波 =====
  pitch = IMU_KalmanUpdate(&pitch_kalman, raw_pitch, gx_dps, dt);
  roll  = IMU_KalmanUpdate(&roll_kalman, raw_roll, gy_dps, dt);
  yaw   = IMU_KalmanUpdate(&yaw_kalman, raw_yaw, gz_dps, dt);

  // ===== 第八步：漂移检测和自动校正 =====
  static float accumulated_drift_time = 0.0f;
  if (IMU_DetectDrift(pitch, roll, yaw, dt)) {
    accumulated_drift_time += dt;
    // 如果连续检测到漂移超过3秒，强制重新校准零偏
    if (accumulated_drift_time > 3.0f) {
      printf("强制重新校准零偏...\r\n");
      gyro_bias.history_count = 0;  // 重置校准状态
      gyro_bias.static_time   = 0;
      accumulated_drift_time  = 0.0f;
    }
  } else {
    accumulated_drift_time = 0.0f;  // 重置累积时间
  }

  // ===== 第九步：更新历史数据 =====
  last_pitch = pitch;
  last_roll  = roll;
  last_yaw   = yaw;

  // ===== 第十步：输出结果 =====
  ol_lsm[0] = pitch;
  ol_lsm[1] = roll;
  ol_lsm[2] = yaw;

  // 定期输出调试信息
  static uint32_t debug_counter = 0;
  if (++debug_counter % 500 == 0) {  // 每500次采样输出一次
    printf("姿态角 - Pitch: %.2f°, Roll: %.2f°, Yaw: %.2f°\r\n", pitch, roll, yaw);
    printf("零偏补偿 - X: %.2fmdps, Y: %.2fmdps, Z: %.2fmdps\r\n", gyro_bias.x,
           gyro_bias.y, gyro_bias.z);
    printf("校准状态 - 静止时间: %ld, 历史数据: %d/100\r\n", gyro_bias.static_time,
           gyro_bias.history_count);
  }
}
