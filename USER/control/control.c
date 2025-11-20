#include "control.h"

void Wzt_mec_run(int X)              
{
	int motor_a = -X ; 
	int motor_b = X ;
	int motor_c = -X ; 
	int motor_d = X ;
	int Threshold = 7200;             //ÏÞËÙ7200
	if (Threshold <= motor_a)   motor_a = Threshold;
	if (-Threshold >= motor_a)  motor_a =-Threshold;

	if (Threshold <= motor_b)   motor_b = Threshold;
	if (-Threshold >= motor_b)  motor_b =-Threshold;

	if (Threshold <= motor_c)   motor_c = Threshold;
	if (-Threshold >= motor_c)  motor_c =-Threshold;

	if (Threshold <= motor_d)   motor_d = Threshold;
	if (-Threshold >= motor_d)  motor_d =-Threshold;
	
	Set_pwm(motor_a, motor_b,motor_c,motor_d);
}

void Set_pwm(int motor_a,int motor_b,int motor_c,int motor_d)
{
	Motor_a(motor_a);    //ÓÒºóÂÖchannel1
	Motor_b(motor_b);    //×óºóÂÖchannel2
	Motor_c(motor_c);    //ÓÒÇ°ÂÖchannel3
	Motor_d(motor_d);    //×óÇ°ÂÖchannel4
}

void Motor_a(int motor_a)      // ÓÒºóÂÖchannel
{
	if(motor_a>0){
		HAL_GPIO_WritePin(MT_AIN2_GPIO_Port,MT_AIN2_Pin,GPIO_PIN_SET); 
		HAL_GPIO_WritePin(MT_AIN1_GPIO_Port,MT_AIN1_Pin,GPIO_PIN_RESET);
	}
	else{
		HAL_GPIO_WritePin(MT_AIN2_GPIO_Port,MT_AIN2_Pin,GPIO_PIN_RESET); 
		HAL_GPIO_WritePin(MT_AIN1_GPIO_Port,MT_AIN1_Pin,GPIO_PIN_SET);
	}
	PWMA=abs(motor_a);
}
void Motor_b(int motor_b)      //×óºóÂÖ channel2
{
	if(motor_b>0){
		HAL_GPIO_WritePin(MT_BIN2_GPIO_Port,MT_BIN2_Pin,GPIO_PIN_SET);  
		HAL_GPIO_WritePin(MT_BIN1_GPIO_Port,MT_BIN1_Pin,GPIO_PIN_RESET);
	}
	else{ 	
		HAL_GPIO_WritePin(MT_BIN2_GPIO_Port,MT_BIN2_Pin,GPIO_PIN_RESET);  
		HAL_GPIO_WritePin(MT_BIN1_GPIO_Port,MT_BIN1_Pin,GPIO_PIN_SET);
	}
	PWMB=abs(motor_b);
}
void Motor_c(int motor_c)      //ÓÒÇ°ÂÖchannel3
{
	if(motor_c>0){
		HAL_GPIO_WritePin(MT_CIN2_GPIO_Port,MT_CIN2_Pin,GPIO_PIN_SET); 
		HAL_GPIO_WritePin(MT_CIN1_GPIO_Port,MT_CIN1_Pin,GPIO_PIN_RESET);
	}
	else{
		HAL_GPIO_WritePin(MT_CIN2_GPIO_Port,MT_CIN2_Pin,GPIO_PIN_RESET); 
		HAL_GPIO_WritePin(MT_CIN1_GPIO_Port,MT_CIN1_Pin,GPIO_PIN_SET);
	}
	PWMC=abs(motor_c);
}
void Motor_d(int motor_d)      //×óÇ°ÂÖchannel4
{
	if(motor_d>0){
		HAL_GPIO_WritePin(MT_DIN2_GPIO_Port,MT_DIN2_Pin,GPIO_PIN_SET);  
		HAL_GPIO_WritePin(MT_DIN1_GPIO_Port,MT_DIN1_Pin,GPIO_PIN_RESET);
	}
	else{ 	
		HAL_GPIO_WritePin(MT_DIN2_GPIO_Port,MT_DIN2_Pin,GPIO_PIN_RESET);  
		HAL_GPIO_WritePin(MT_DIN1_GPIO_Port,MT_DIN1_Pin,GPIO_PIN_SET);
	}
	PWMD=abs(motor_d);
}
