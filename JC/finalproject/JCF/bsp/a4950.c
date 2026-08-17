#include "a4950.h"

// 引脚映射：电机编号 1~5，每个电机[IN1, IN2]
static GPIO_TypeDef* motor_ports[A4950_MOTOR_COUNT][2] = {
    {GPIOE, GPIOE},  // 电机1
    {GPIOE, GPIOE},  // 电机2
    {GPIOE, GPIOE},  // 电机3
    {GPIOE, GPIOE},  // 电机4
    {GPIOE, GPIOE}   // 电机5
};

static uint16_t motor_pins[A4950_MOTOR_COUNT][2] = {
    {GPIO_PIN_0, GPIO_PIN_1},   // 电机1: PE0(IN1), PE1(IN2)
    {GPIO_PIN_2, GPIO_PIN_5},   // 电机2: PE2(IN1), PE5(IN2)
    {GPIO_PIN_6, GPIO_PIN_7},   // 电机3: PE6(IN1), PE7(IN2)
    {GPIO_PIN_8, GPIO_PIN_10},  // 电机4: PE8(IN1), PE10(IN2)
    {GPIO_PIN_12, GPIO_PIN_13}  // 电机5: PE12(IN1), PE13(IN2)
};

static int8_t motor_dir[A4950_MOTOR_COUNT] = {0};

/**
 * @brief  初始化所有电机 GPIO，输出全低，停止
 */
void A4950_Init(void)
{
    for (int i = 0; i < A4950_MOTOR_COUNT; i++) {
        HAL_GPIO_WritePin(motor_ports[i][0], motor_pins[i][0], GPIO_PIN_RESET);
        HAL_GPIO_WritePin(motor_ports[i][1], motor_pins[i][1], GPIO_PIN_RESET);
    }
    // GPIO 时钟和模式已在 CubeMX 生成的 HAL_Init/MX_GPIO_Init 中完成
}

/**
 * @brief  控制电机方向
 * @param  motor : 1~5
 * @param  dir   : 1 正转 (IN1=1,IN2=0)
 *                -1 反转 (IN1=0,IN2=1)
 *                 0 停止 (IN1=0,IN2=0)
 */
void A4950_SetMotor(uint8_t motor, int8_t dir)
{
    if (motor < 1 || motor > A4950_MOTOR_COUNT) return;
    uint8_t idx = motor - 1;
    motor_dir[idx] = dir;

    GPIO_PinState in1, in2;
    if (dir == 1) {
        in1 = GPIO_PIN_SET; in2 = GPIO_PIN_RESET;
    } else if (dir == -1) {
        in1 = GPIO_PIN_RESET; in2 = GPIO_PIN_SET;
    } else {
        in1 = GPIO_PIN_RESET; in2 = GPIO_PIN_RESET;
    }

    HAL_GPIO_WritePin(motor_ports[idx][0], motor_pins[idx][0], in1);
    HAL_GPIO_WritePin(motor_ports[idx][1], motor_pins[idx][1], in2);
}

/**
 * @brief  读取电机当前方向（来自缓存，非引脚）
 */
int8_t A4950_GetMotorDir(uint8_t motor)
{
    if (motor < 1 || motor > A4950_MOTOR_COUNT) return 0;
    return motor_dir[motor - 1];
}
