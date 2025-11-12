/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2025-02-10 17:24:28
 * @LastEditors: DaiYe
 * @LastEditTime: 2025-02-14 14:37:21
 */
#ifndef __IMU_H__
#define __IMU_H__
#include "main.h"
#include "app_function.h"
#include "math.h"

#define squa(Sq) (((float)Sq) * ((float)Sq))

void IMU_Updata(float ax, float ay, float az, float gx, float gy, float gz, float dt);

#endif
