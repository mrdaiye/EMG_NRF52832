#ifndef __ATTITUDE_H
#define __ATTITUDE_H

#include "main.h"
#include "log.h"
struct IMU_Angle
{
	double pitch;
	double roll;
	double yaw;
};
extern struct IMU_Angle angle;
void MahonyImuUpdate(double gx, double gy, double gz, double ax, double ay, double az,struct IMU_Angle* angle);//g表陀螺仪，a表加计

#endif 
