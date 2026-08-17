#ifndef __A4950_H
#define __A4950_H

#include "stm32f4xx_hal.h"
#include "mymain.h"

#define A4950_MOTOR_COUNT 5

void A4950_Init(void);
void A4950_SetMotor(uint8_t motor, int8_t dir); // motor: 1~5, dir: 1正转, -1反转, 0停止
int8_t A4950_GetMotorDir(uint8_t motor);

#endif
