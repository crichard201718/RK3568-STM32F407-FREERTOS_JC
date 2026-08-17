#include "encoder.h"

extern TIM_HandleTypeDef htim2;

void Encoder_Init(void) {
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
}

int16_t Encoder_Get_Count(void) {
    int16_t cnt = (int16_t)__HAL_TIM_GET_COUNTER(&htim2);
    __HAL_TIM_SET_COUNTER(&htim2, 0);
    return cnt;
}

int16_t Encoder_Get_Speed(void) {
    return Encoder_Get_Count();       // 直接返回本次增量（与中断周期匹配）
}
