#ifndef __MOTOR_H
#define __MOTOR_H
#include "stm32f1xx_hal.h"

// µç»ú±àºÅ 1~6
void Motor_Init(uint8_t motor);
void Motor_SetSpeed(uint8_t motor, int16_t pwm); // pwm: -7199 ~ 7199
void Motor_All_Stop(void);
#endif
