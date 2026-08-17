#include "mymain.h"

uint8_t location_flag = 0;
uint8_t key_num = 0;
void set_up()
{
	HAL_TIM_Base_Start(&htim1);
	HAL_TIM_Base_Start(&htim2);
	HAL_TIM_Base_Start(&htim3);
	HAL_TIM_Base_Start_IT(&htim4);
	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_1);
}

void loop()
{
//	if(key_num == 1)
//	{
//		location_flag = 1;
//		key_num = 0;
//	}
//	if(key_num == 2)
//	{
//		location_flag = 2;
//		key_num = 0;
//	}
//	if(location_flag == 0)
//	{
//		servo_chgAngle(&htim1,0);
//		servo_chgAngle(&htim2,0);
//		servo_chgAngle(&htim3,0);
//	}
//	if(location_flag == 1)
//	{
//		servo_chgAngle(&htim1,0);
//		servo_chgAngle(&htim2,0);
//		servo_chgAngle(&htim3,0);
//	}
//	if(location_flag == 2)
//	{
//		servo_chgAngle(&htim1,0);
//		servo_chgAngle(&htim2,0);
//		servo_chgAngle(&htim3,0);
//	}
//	servo_chgAngle(&htim1,0);
	__HAL_TIM_SetCompare(&htim2,TIM_CHANNEL_1,500);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM4)
	{
		key_num = Key_GetNum();
	}
}
