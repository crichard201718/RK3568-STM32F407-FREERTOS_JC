#ifndef __MOTOR_ENCODER_H_
#define __MOTOR_ENCODER_H_

#include "stm32f4xx_hal.h"

// 配置参数
#define MOTOR_NUM       2       // 电机数量
#define ENCODER_PPR     44      // 电机编码器单圈脉冲
#define MOTOR_RATIO     30      // 电机减速比

// PID结构体 (独立参数，自动限幅)
typedef struct {
    float Kp;          // 比例系数
    float Ki;          // 积分系数
    float Kd;          // 微分系数
    float err;         // 当前误差
    float last_err;    // 上一次误差
    float integral;    // 积分累加
    float output;      // PID输出
} PID_TypeDef;

// 电机总结构体 (驱动+编码器+PID 三合一)
typedef struct {
    // 硬件配置
    TIM_HandleTypeDef *htim_pwm;
    uint32_t channel;
    GPIO_TypeDef *dir_port;
    uint16_t dir_pin1, dir_pin2;
    TIM_HandleTypeDef *htim_enc;

    // 运行数据
    int32_t pulse;      // 当前位置(脉冲)
    int32_t target;     // 目标位置(脉冲)
    float rpm;          // 实时转速
    PID_TypeDef pid;    // 独立PID控制器
} Motor_TypeDef;

// 全局电机对象
extern Motor_TypeDef motor[MOTOR_NUM];

// 核心API (总共5个函数，极简易用)
void Motor_InitAll(void);                // 初始化所有电机
void Motor_SetSpeed(uint8_t id, int16_t speed); // 手动速度(-1000~1000)
void Motor_SampleSpeed(uint8_t id);      // 10ms测速
void Motor_SetTargetPos(uint8_t id, int32_t pos); // 设置目标位置(脉冲)
void Motor_PID_PosControl(uint8_t id);  // 10ms执行PID位置闭环

#endif
