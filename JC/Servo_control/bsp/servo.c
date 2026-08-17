#include "servo.h"

void servo_chgAngle(TIM_HandleTypeDef *htim, uint16_t angle)
{
	float duty_ratio = 2.5f + (angle / 180.0f) * 10.0f;
	uint32_t cycle = (uint32_t)(2000 * duty_ratio / 100.0f);
	__HAL_TIM_SetCompare(htim,TIM_CHANNEL_1,cycle);
}
