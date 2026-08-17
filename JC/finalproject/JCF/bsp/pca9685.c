#include "pca9685.h"

// 内部 I2C 句柄（初始化时赋值）
static I2C_HandleTypeDef *_hi2c;

/**
 * @brief  写单个寄存器
 */
static void PCA9685_WriteReg(uint8_t reg, uint8_t value)
{
    HAL_I2C_Mem_Write(_hi2c, PCA9685_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);
}

/**
 * @brief  读单个寄存器
 */
static uint8_t PCA9685_ReadReg(uint8_t reg)
{
    uint8_t val;
    HAL_I2C_Mem_Read(_hi2c, PCA9685_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, &val, 1, 100);
    return val;
}

/**
 * @brief  初始化 PCA9685，设置频率为 50Hz（舵机标准）
 */
void PCA9685_Init(I2C_HandleTypeDef *hi2c)
{
    _hi2c = hi2c;

    // 复位：将 MODE1 的 bit7 置 1
    PCA9685_WriteReg(PCA9685_MODE1, 0x01);
    HAL_Delay(5);

    // 设置内部时钟并启用自动递增（如果需要）
    uint8_t mode1 = PCA9685_ReadReg(PCA9685_MODE1);
    mode1 &= 0x7F;  // 清除复位位
    mode1 |= 0x20;  // 自动递增
    PCA9685_WriteReg(PCA9685_MODE1, mode1);

    // 设置频率 50Hz
    PCA9685_SetPWMFreq(hi2c, 50);

    // 初始所有通道输出低电平（舵机不动作或中位？可设中位 90 度）
    for (int i = 0; i < 16; i++) {
        PCA9685_SetPWM(hi2c, i, 0, 0);  // 完全关闭
    }
}

/**
 * @brief  设置 PWM 频率
 * @param  freq: 频率（典型 50Hz）
 */
void PCA9685_SetPWMFreq(I2C_HandleTypeDef *hi2c, uint16_t freq)
{
    // 计算 prescale = (25MHz / (4096 * freq)) - 1
    float prescaleval = 25000000.0f / 4096.0f / (float)freq;
    prescaleval -= 1.0f;
    uint8_t prescale = (uint8_t)(prescaleval + 0.5f);

    uint8_t oldmode = PCA9685_ReadReg(PCA9685_MODE1);
    uint8_t newmode = (oldmode & 0x7F) | 0x10; // 进入 SLEEP
    PCA9685_WriteReg(PCA9685_MODE1, newmode);
    PCA9685_WriteReg(PCA9685_PRESCALE, prescale);
    PCA9685_WriteReg(PCA9685_MODE1, oldmode);
    HAL_Delay(5);
    // 开启自动递增
    PCA9685_WriteReg(PCA9685_MODE1, oldmode | 0x20);
}

/**
 * @brief  设置单个通道的 PWM 输出
 * @param  channel: 0~15
 * @param  on: 高电平开始时间（0~4095）
 * @param  off: 高电平结束时间（0~4095）
 */
void PCA9685_SetPWM(I2C_HandleTypeDef *hi2c, uint8_t channel, uint16_t on, uint16_t off)
{
    _hi2c = hi2c;
    uint8_t reg = PCA9685_LED0_ON_L + 4 * channel;
    uint8_t data[4] = {
        (uint8_t)(on & 0xFF),
        (uint8_t)(on >> 8),
        (uint8_t)(off & 0xFF),
        (uint8_t)(off >> 8)
    };
    HAL_I2C_Mem_Write(_hi2c, PCA9685_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, data, 4, 100);
}

/**
 * @brief  控制舵机角度
 * @param  channel: 舵机通道号（0~3 对应你 4 个舵机）
 * @param  angle: 角度（0~180 度）
 * @note   脉宽映射：0度->500us，180度->2500us，50Hz 周期 20ms，4096分辨率
 *         脉宽对应 off 值 = pulse_width / 20000 * 4096
 */
void PCA9685_SetServoAngle(I2C_HandleTypeDef *hi2c, uint8_t channel, float angle)
{
    // 限制角度范围
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;

    // 脉宽 us = 500 + (angle/180)*(2500-500) = 500 + angle*11.111
    uint16_t pulse_us = (uint16_t)(500 + angle * (2000.0f / 180.0f));
    // 计算 off 计数值（周期=4096对应20000us）
    uint16_t off = (uint16_t)(pulse_us * 4096.0f / 20000.0f);

    PCA9685_SetPWM(hi2c, channel, 0, off);
}

/**
 * @brief  便捷函数：同时控制三个舵机（1、2、3 号）
 * @param  hi2c   : I2C 句柄
 * @param  angle1 : 舵机1角度 (0~180)
 * @param  angle2 : 舵机2角度 (0~180)
 * @param  angle3 : 舵机3角度 (0~180)
 */
void PCA9685_SetServoAngles(I2C_HandleTypeDef *hi2c, float angle1, float angle2, float angle3)
{
    PCA9685_SetServoAngle(hi2c, 0, angle1);  // 通道0 -> 舵机1
    PCA9685_SetServoAngle(hi2c, 1, angle2);  // 通道1 -> 舵机2
    PCA9685_SetServoAngle(hi2c, 2, angle3);  // 通道2 -> 舵机3
}
