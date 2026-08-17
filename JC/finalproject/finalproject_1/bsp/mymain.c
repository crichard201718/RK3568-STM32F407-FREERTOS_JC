#include "mymain.h"
#include "motor.h"
#include "pca9685.h"

extern I2C_HandleTypeDef hi2c1;     // CubeMX 生成的 I2C1 句柄

/* ========== 加热控制引脚（请根据实际接线修改） ========== */
#define HEAT_PORT   GPIOC
#define HEAT_PIN    GPIO_PIN_13       // 示例：PC13，高电平加热

/* ========== 步骤状态机 ========== */
typedef enum {
    SEQUENCE_IDLE = 0,
    SEQUENCE_RUNNING
} SequenceState_t;

SequenceState_t seq_state = SEQUENCE_IDLE;
uint8_t seq_step = 0;
uint32_t step_start_tick = 0;

void Sequence_Start(void) {
    seq_state = SEQUENCE_RUNNING;
    seq_step = 1;
    step_start_tick = HAL_GetTick();
}

void Sequence_Stop(void) {
    seq_state = SEQUENCE_IDLE;
    seq_step = 0;
    Motor_All_Stop();
}

void State_Machine_Run(void) {
    if (seq_state == SEQUENCE_IDLE) return;

    switch (seq_step) {
        case 1:
            // 步骤1：输送轮输送胶带（电机1反转，3秒）
            Motor_SetSpeed(1, -3600);
            if (HAL_GetTick() - step_start_tick >= 3000) {
                Motor_SetSpeed(1, 0);
                seq_step = 10;          // 进入插入的延时1
                step_start_tick = HAL_GetTick();
            }
            break;

        case 10:
            // 插入延时：1.5秒
            if (HAL_GetTick() - step_start_tick >= 1500) {
                seq_step = 2;           // 延时结束，进入原来的步骤2
                step_start_tick = HAL_GetTick();
            }
            break;

        case 2:
            // 步骤2：胶带夹向上（电机2正转，1.5秒）
            Motor_SetSpeed(2, 3600);
            if (HAL_GetTick() - step_start_tick >= 1500) {
                Motor_SetSpeed(2, 0);
                seq_step = 3;
                step_start_tick = HAL_GetTick();
            }
            break;

        case 3:
            // 步骤3：槽盖打开（电机3反转，4秒）
            Motor_SetSpeed(3, -3600);
            if (HAL_GetTick() - step_start_tick >= 4000) {
                Motor_SetSpeed(3, 0);
                seq_step = 4;
                step_start_tick = HAL_GetTick();
            }
            break;

        case 4:
            // 步骤4：输送轮回收胶带（电机1正转，1.5秒）
            Motor_SetSpeed(1, 3600);
            if (HAL_GetTick() - step_start_tick >= 1500) {
                Motor_SetSpeed(1, 0);
                seq_step = 5;
                step_start_tick = HAL_GetTick();
            }
            break;

        case 5:
            // 步骤5：加热模块上升（电机4反转，3.5秒）
            Motor_SetSpeed(4, -3600);
            if (HAL_GetTick() - step_start_tick >= 4000) {
                Motor_SetSpeed(4, 0);
                seq_step = 6;
                step_start_tick = HAL_GetTick();
            }
            break;

        case 6:
            // 步骤6：停留2秒（热粘合）
            if (HAL_GetTick() - step_start_tick >= 2000) {
                // 启动两组件向下运动
                Motor_SetSpeed(2, -3600);   // 胶带夹向下
                Motor_SetSpeed(4, 3600);    // 加热模块向下
                seq_step = 7;
                step_start_tick = HAL_GetTick();
            }
            break;

        case 7:
            // 两组件向下运动，4秒后停止
            Motor_SetSpeed(2, -4800);
            Motor_SetSpeed(4, 3600);
            if (HAL_GetTick() - step_start_tick >= 4000) {
                Motor_SetSpeed(2, 0);
                Motor_SetSpeed(4, 0);
                seq_step = 8;               // 进入剪刀舵机步骤
                step_start_tick = HAL_GetTick();
            }
            break;

        case 8:
            // 步骤7：剪刀舵机剪切（通道1，10°→140°→停留1秒→回10°）
            {
                static uint8_t servo_substep = 0;   // 0:转到140，1:停留，2:回10并完成
                static uint32_t servo_sub_tick = 0;

                if (servo_substep == 0) {
                    PCA9685_SetServoAngle(&hi2c1, 1, 150.0f);
                    servo_substep = 1;
                    servo_sub_tick = HAL_GetTick();
                } else if (servo_substep == 1) {
                    if (HAL_GetTick() - servo_sub_tick >= 1000) {  // 停留1秒
                        PCA9685_SetServoAngle(&hi2c1, 1, 10.0f);
                        servo_substep = 2;
                        servo_sub_tick = HAL_GetTick();
                    }
                } else if (servo_substep == 2) {
                    if (HAL_GetTick() - servo_sub_tick >= 300) {
                        servo_substep = 0;   // 重置
                        seq_step = 11;       // 进入插入的延时2
                        step_start_tick = HAL_GetTick();
                    }
                }
            }
            break;

        case 11:
            // 插入延时：7秒
            if (HAL_GetTick() - step_start_tick >= 7000) {
                seq_step = 9;           // 延时结束，进入槽盖闭合
                step_start_tick = HAL_GetTick();
            }
            break;

        case 9:
            // 步骤8：槽盖闭合（电机3正转，4秒）
            Motor_SetSpeed(3, 3600);
            if (HAL_GetTick() - step_start_tick >= 4000) {
                Motor_SetSpeed(3, 0);
                Sequence_Stop();    // 流程结束，回到空闲
            }
            break;

        default:
            Sequence_Stop();
            break;
    }
}

void setup(void) {
    // 使能 STBY
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);

    // ---------- 加热模块上电即开始加热 ----------
    HAL_GPIO_WritePin(HEAT_PORT, HEAT_PIN, GPIO_PIN_SET);

    // 初始化 6 个电机
    for (int i = 1; i <= 6; i++) {
        Motor_Init(i);
    }

    // 初始化 PCA9685 舵机驱动
    PCA9685_Init(&hi2c1);

    // 将舵机预置到初始角度（10°）
    PCA9685_SetServoAngle(&hi2c1, 1, 10.0f);

    Sequence_Start();
}

void loop(void) {
    State_Machine_Run();
}