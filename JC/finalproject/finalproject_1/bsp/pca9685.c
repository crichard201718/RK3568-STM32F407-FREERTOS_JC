#include "pca9685.h"

#define PCA9685_ADDRESS  0x80
#define MODE1             0x00
#define PRESCALE          0xFE
#define LED0_ON_L         0x06

static void PCA9685_WriteReg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t value) {
    HAL_I2C_Mem_Write(hi2c, PCA9685_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);
}

static uint8_t PCA9685_ReadReg(I2C_HandleTypeDef *hi2c, uint8_t reg) {
    uint8_t val;
    HAL_I2C_Mem_Read(hi2c, PCA9685_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, &val, 1, 100);
    return val;
}

void PCA9685_Init(I2C_HandleTypeDef *hi2c) {
    PCA9685_WriteReg(hi2c, MODE1, 0x01);
    HAL_Delay(5);
    uint8_t mode1 = PCA9685_ReadReg(hi2c, MODE1);
    mode1 &= 0x7F;
    mode1 |= 0x20;
    PCA9685_WriteReg(hi2c, MODE1, mode1);
    PCA9685_SetPWMFreq(hi2c, 50);
    for (int i = 0; i < 16; i++) {
        PCA9685_SetPWM(hi2c, i, 0, 0);
    }
}

void PCA9685_SetPWMFreq(I2C_HandleTypeDef *hi2c, uint16_t freq) {
    float prescaleval = 25000000.0f / 4096.0f / (float)freq;
    prescaleval -= 1.0f;
    uint8_t prescale = (uint8_t)(prescaleval + 0.5f);

    uint8_t oldmode = PCA9685_ReadReg(hi2c, MODE1);
    uint8_t newmode = (oldmode & 0x7F) | 0x10;
    PCA9685_WriteReg(hi2c, MODE1, newmode);
    PCA9685_WriteReg(hi2c, PRESCALE, prescale);
    PCA9685_WriteReg(hi2c, MODE1, oldmode);
    HAL_Delay(5);
    PCA9685_WriteReg(hi2c, MODE1, oldmode | 0x20);
}

void PCA9685_SetPWM(I2C_HandleTypeDef *hi2c, uint8_t channel, uint16_t on, uint16_t off) {
    uint8_t reg = LED0_ON_L + 4 * channel;
    uint8_t data[4] = {
        (uint8_t)(on & 0xFF),
        (uint8_t)(on >> 8),
        (uint8_t)(off & 0xFF),
        (uint8_t)(off >> 8)
    };
    HAL_I2C_Mem_Write(hi2c, PCA9685_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, data, 4, 100);
}

void PCA9685_SetServoAngle(I2C_HandleTypeDef *hi2c, uint8_t channel, float angle) {
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;
    uint16_t pulse = (uint16_t)(500 + angle * (2000.0f / 180.0f));
    uint16_t off = (uint16_t)(pulse * 4096.0f / 20000.0f);
    PCA9685_SetPWM(hi2c, channel, 0, off);
}
