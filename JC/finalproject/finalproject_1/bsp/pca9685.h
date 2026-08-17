#ifndef __PCA9685_H
#define __PCA9685_H

#include "stm32f1xx_hal.h"

void PCA9685_Init(I2C_HandleTypeDef *hi2c);
void PCA9685_SetPWMFreq(I2C_HandleTypeDef *hi2c, uint16_t freq);
void PCA9685_SetPWM(I2C_HandleTypeDef *hi2c, uint8_t channel, uint16_t on, uint16_t off);
void PCA9685_SetServoAngle(I2C_HandleTypeDef *hi2c, uint8_t channel, float angle);

#endif
