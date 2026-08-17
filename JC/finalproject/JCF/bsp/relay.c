// relay.c
#include "relay.h"

void Relay_Init(void)
{
    __HAL_RCC_GPIOD_CLK_ENABLE();
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = RELAY_ALL_PINS;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(RELAY_PORT, &GPIO_InitStruct);
    
    // 初始全部断开（低电平）
    Relay_SetAll(0x00);
}

void Relay_Set(uint8_t num, uint8_t state)
{
    if (num < 1 || num > 8) return;
    uint16_t pin = (uint16_t)(RELAY_PIN_1 << (num - 1));
    if (state == RELAY_ON_LEVEL) {
        HAL_GPIO_WritePin(RELAY_PORT, pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(RELAY_PORT, pin, GPIO_PIN_RESET);
    }
}

void Relay_SetAll(uint8_t value)
{
    for (int i = 0; i < 8; i++) {
        Relay_Set(i + 1, (value >> i) & 0x01);
    }
}

uint8_t Relay_GetAll(void)
{
    uint8_t ret = 0;
    uint32_t idr = RELAY_PORT->IDR;
    for (int i = 0; i < 8; i++) {
        uint16_t pin = (uint16_t)(RELAY_PIN_1 << i);
        if ((idr & pin) == pin) {
            ret |= (1 << i);
        }
    }
    // 注意：读取的是实际引脚电平，与ON_LEVEL对应
    if (RELAY_ON_LEVEL == 0) {
        ret = ~ret; // 低电平有效时取反
    }
    return ret & 0xFF;
}
