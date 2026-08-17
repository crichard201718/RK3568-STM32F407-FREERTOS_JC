#include "motor_encoder.h"

//使用示例
//① 必备：10ms 定时器配置（CubeMX）
//开启 TIM4 通用定时器
//PSC=8399，ARR=199 → 10ms 中断
//开启 TIM4 中断

//// 系统初始化 + CubeMX初始化后
//Motor_InitAll();

//// 定时器中断回调函数 (stm32f4xx_it.c 或 main.c)
//void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
//{
//    if(htim->Instance == TIM4) // 10ms中断
//    {
//        // 自动测速
//        Motor_SampleSpeed(0);
//        Motor_SampleSpeed(1);
//        // 自动PID位置闭环
//        Motor_PID_PosControl(0);
//        Motor_PID_PosControl(1);
//    }
//}

//// 单位：编码器脉冲
//// JGB37-520 减速比30：一圈脉冲 = 44*30 = 1320 脉冲

//// 电机1 转到 1320 脉冲位置 (1圈)
//Motor_SetTargetPos(0, 1320);  

//// 电机2 转到 2640 脉冲位置 (2圈)
//Motor_SetTargetPos(1, 2640);  

//// 电机1 回到 0 点
//Motor_SetTargetPos(0, 0);

//// 当前位置(脉冲)
//int32_t pos1 = motor[0].pulse;
//// 目标位置
//int32_t target1 = motor[0].target;
//// 实时转速
//float speed1 = motor[0].rpm;

//关键参数说明（新手必看）
//位置换算
//编码器单圈脉冲：44
//减速比：30
//电机输出轴转 1 圈 = 44×30 = 1320 个脉冲

//// 初始参数
//Kp=6.0, Ki=0.2, Kd=0.1
//// 微调规则：
//// 1. 抖动大 → 减小Kp
//// 2. 定位不准 → 增大Kp / 微调Ki
//// 3. 过冲大 → 减小Kp，增大Kd


// 外部定时器句柄 (CubeMX自动生成)
extern TIM_HandleTypeDef htim1;  // PWM定时器
extern TIM_HandleTypeDef htim2;  // 电机1编码器
extern TIM_HandleTypeDef htim3;  // 电机2编码器

// 电机实例 (硬件绑定，标准配置)
Motor_TypeDef motor[MOTOR_NUM] = {
    // 电机1
    {
        .htim_pwm = &htim1, .channel = TIM_CHANNEL_1,
        .dir_port = GPIOA, .dir_pin1 = GPIO_PIN_0, .dir_pin2 = GPIO_PIN_1,
        .htim_enc = &htim2, .pulse=0, .target=0, .rpm=0,
        // PID初始参数 (位置闭环通用参数，可微调)
        .pid = {6.0f, 0.2f, 0.1f, 0,0,0,0}
    },
    // 电机2
    {
        .htim_pwm = &htim1, .channel = TIM_CHANNEL_2,
        .dir_port = GPIOA, .dir_pin1 = GPIO_PIN_2, .dir_pin2 = GPIO_PIN_3,
        .htim_enc = &htim3, .pulse=0, .target=0, .rpm=0,
        .pid = {6.0f, 0.2f, 0.1f, 0,0,0,0}
    }
};

// 内部函数：设置电机方向
static void Motor_SetDir(Motor_TypeDef *m, uint8_t dir) {
    if(dir) {
        HAL_GPIO_WritePin(m->dir_port, m->dir_pin1, GPIO_PIN_SET);
        HAL_GPIO_WritePin(m->dir_port, m->dir_pin2, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(m->dir_port, m->dir_pin1, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(m->dir_port, m->dir_pin2, GPIO_PIN_SET);
    }
}

// 初始化所有电机
void Motor_InitAll(void) {
    GPIO_InitTypeDef gpio_conf = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();

    for(uint8_t i=0; i<MOTOR_NUM; i++) {
        gpio_conf.Pin = motor[i].dir_pin1 | motor[i].dir_pin2;
        gpio_conf.Mode = GPIO_MODE_OUTPUT_PP;
        gpio_conf.Pull = GPIO_NOPULL;
        gpio_conf.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(motor[i].dir_port, &gpio_conf);
    }

    // 启动PWM + 编码器
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
}

// 手动设置速度 (-1000反转 ~ 0停止 ~ 1000正转)
void Motor_SetSpeed(uint8_t id, int16_t speed) {
    if(id >= MOTOR_NUM) return;
    Motor_TypeDef *m = &motor[id];

    if(speed > 1000) speed=1000;
    if(speed < -1000) speed=-1000;

    if(speed == 0) {
        HAL_GPIO_WritePin(m->dir_port, m->dir_pin1|m->dir_pin2, GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(m->htim_pwm, m->channel, 0);
        return;
    }

    Motor_SetDir(m, speed>0);
    __HAL_TIM_SET_COMPARE(m->htim_pwm, m->channel, speed>0 ? speed : -speed);
}

// 10ms测速 (必须调用)
void Motor_SampleSpeed(uint8_t id) {
    if(id >= MOTOR_NUM) return;
    Motor_TypeDef *m = &motor[id];
    int32_t cnt = __HAL_TIM_GET_COUNTER(m->htim_enc);
    __HAL_TIM_SET_COUNTER(m->htim_enc, 0);
    m->pulse += cnt;
    m->rpm = (float)cnt * 600.0f / (ENCODER_PPR * MOTOR_RATIO);
}

// 设置目标位置 (单位：编码器脉冲)
void Motor_SetTargetPos(uint8_t id, int32_t pos) {
    if(id >= MOTOR_NUM) return;
    motor[id].target = pos;
}

// PID位置闭环计算 (10ms调用一次！核心函数)
void Motor_PID_PosControl(uint8_t id) {
    if(id >= MOTOR_NUM) return;
    Motor_TypeDef *m = &motor[id];
    PID_TypeDef *pid = &m->pid;

    // 1. 计算位置误差
    pid->err = m->target - m->pulse;
    // 2. 位置式PID算法
    pid->integral += pid->err;
    // 积分限幅 (防止饱和)
    if(pid->integral > 1000) pid->integral = 1000;
    if(pid->integral < -1000) pid->integral = -1000;
    // 3. PID输出计算
    pid->output = pid->Kp * pid->err + pid->Ki * pid->integral + pid->Kd * (pid->err - pid->last_err);
    pid->last_err = pid->err;

    // 4. 输出限幅 (-1000~1000) 直接控制电机
    if(pid->output > 1000) pid->output = 1000;
    if(pid->output < -1000) pid->output = -1000;

    // 5. 自动控制电机到达目标位置
    Motor_SetSpeed(id, (int16_t)pid->output);
}
