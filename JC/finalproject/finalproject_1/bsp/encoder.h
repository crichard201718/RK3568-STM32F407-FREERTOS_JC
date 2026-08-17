#ifndef __ENCODER_H
#define __ENCODER_H
#include "stm32f1xx_hal.h"
#include "mymain.h"
void Encoder_Init(void);
int16_t Encoder_Get_Count(void);      // 获取当前计数值（会清零）
int16_t Encoder_Get_Speed(void);      // 获取速度（单位：脉冲/10ms）
#endif
