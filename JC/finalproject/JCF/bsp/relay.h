// relay.h
#ifndef __RELAY_H
#define __RELAY_H

#include "stm32f4xx_hal.h"

#define RELAY_PORT  GPIOD
#define RELAY_PIN_1 GPIO_PIN_8
#define RELAY_PIN_2 GPIO_PIN_9
#define RELAY_PIN_3 GPIO_PIN_10
#define RELAY_PIN_4 GPIO_PIN_11
#define RELAY_PIN_5 GPIO_PIN_12
#define RELAY_PIN_6 GPIO_PIN_13
#define RELAY_PIN_7 GPIO_PIN_14
#define RELAY_PIN_8 GPIO_PIN_15
#define RELAY_ALL_PINS (RELAY_PIN_1|RELAY_PIN_2|RELAY_PIN_3|RELAY_PIN_4|RELAY_PIN_5|RELAY_PIN_6|RELAY_PIN_7|RELAY_PIN_8)

// 驱动电平：1=高电平吸合，0=低电平吸合（待定，可随时修改）
#define RELAY_ON_LEVEL  1

void Relay_Init(void);
void Relay_Set(uint8_t num, uint8_t state); // num=1~8, state=0/1
void Relay_SetAll(uint8_t value);           // value低8位对应8个继电器
uint8_t Relay_GetAll(void);                 // 返回当前状态

#endif
