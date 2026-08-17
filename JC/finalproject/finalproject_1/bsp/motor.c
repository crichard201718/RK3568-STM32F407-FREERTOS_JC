#include "motor.h"

extern TIM_HandleTypeDef htim1, htim2;

typedef struct {
    TIM_HandleTypeDef *htim;
    uint32_t channel;
    GPIO_TypeDef *ain1_port; uint16_t ain1_pin;
    GPIO_TypeDef *ain2_port; uint16_t ain2_pin;
} MotorDef_t;

static const MotorDef_t motors[6] = {
    // 电机1A (TIM1_CH1)
    { &htim1, TIM_CHANNEL_1, GPIOB, GPIO_PIN_0,  GPIOB, GPIO_PIN_12 },
    // 电机1B (TIM1_CH2)
    { &htim1, TIM_CHANNEL_2, GPIOB, GPIO_PIN_13, GPIOB, GPIO_PIN_14 },
    // 电机2A (TIM1_CH3)
    { &htim1, TIM_CHANNEL_3, GPIOB, GPIO_PIN_15, GPIOA, GPIO_PIN_4  },
    // 电机2B (TIM1_CH4)
    { &htim1, TIM_CHANNEL_4, GPIOA, GPIO_PIN_5,  GPIOA, GPIO_PIN_6  },
    // 电机3A (TIM2_CH1)
    { &htim2, TIM_CHANNEL_1, GPIOA, GPIO_PIN_7,  GPIOB, GPIO_PIN_3  },
    // 电机3B (TIM2_CH2)
    { &htim2, TIM_CHANNEL_2, GPIOB, GPIO_PIN_4,  GPIOB, GPIO_PIN_5  }
};

void Motor_Init(uint8_t motor)
{
    if (motor < 1 || motor > 6) return;
    const MotorDef_t *m = &motors[motor-1];
    HAL_TIM_PWM_Start(m->htim, m->channel);
    Motor_SetSpeed(motor, 0);
}

void Motor_SetSpeed(uint8_t motor, int16_t pwm)
{
    if (motor < 1 || motor > 6) return;
    const MotorDef_t *m = &motors[motor-1];

    if (pwm > 7199) pwm = 7199;
    if (pwm < -7199) pwm = -7199;

    if (pwm > 0) {
        HAL_GPIO_WritePin(m->ain1_port, m->ain1_pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(m->ain2_port, m->ain2_pin, GPIO_PIN_RESET);
    } else if (pwm < 0) {
        HAL_GPIO_WritePin(m->ain1_port, m->ain1_pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(m->ain2_port, m->ain2_pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(m->ain1_port, m->ain1_pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(m->ain2_port, m->ain2_pin, GPIO_PIN_RESET);
    }
    __HAL_TIM_SET_COMPARE(m->htim, m->channel, (uint16_t)(pwm > 0 ? pwm : -pwm));
}

void Motor_All_Stop(void)
{
    for (int i = 1; i <= 6; i++) Motor_SetSpeed(i, 0);
}