#ifndef __CONTROL_H
#define __CONTROL_H
#include "tim.h"
#include "main.h"
#include "lcd.h"

#define PWMA 	  TIM8->CCR1	 //PWMA
#define PWMB 	  TIM8->CCR2	 //PWMB
#define PWMC 	  TIM8->CCR3	 //PWMC
#define PWMD 	  TIM8->CCR4	 //PWMD

void Set_pwm(int motor_a,int motor_b,int motor_c,int motor_d);
void Motor_a(int motor_a);      //左前轮
void Motor_b(int motor_b);      //右前轮
void Motor_c(int motor_c);      //左后轮
void Motor_d(int motor_d);      //右后轮
void Wzt_mec_run(int X);   

#endif 

