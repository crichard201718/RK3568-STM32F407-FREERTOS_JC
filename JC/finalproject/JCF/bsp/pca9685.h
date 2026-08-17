#ifndef __PCA9685_H
#define __PCA9685_H

#include "stm32f4xx_hal.h"

#include "mymain.h"

// PCA9685 I2C 地址（ADDR脚接GND时默认 0x80，有些模块是 0x40 移位）
#define PCA9685_ADDRESS  0x80  // 根据实际模块调整，若地址脚全接地则为 0x80

// 寄存器地址
#define PCA9685_MODE1      0x00
#define PCA9685_PRESCALE   0xFE
#define PCA9685_LED0_ON_L  0x06

void PCA9685_Init(I2C_HandleTypeDef *hi2c);
void PCA9685_SetPWMFreq(I2C_HandleTypeDef *hi2c, uint16_t freq);
void PCA9685_SetPWM(I2C_HandleTypeDef *hi2c, uint8_t channel, uint16_t on, uint16_t off);
void PCA9685_SetServoAngle(I2C_HandleTypeDef *hi2c, uint8_t channel, float angle);

void PCA9685_SetServoAngles(I2C_HandleTypeDef *hi2c, float angle1, float angle2, float angle3);
#endif
