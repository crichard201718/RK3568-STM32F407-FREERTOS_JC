#include "protocol.h"
#include "relay.h"
#include "pca9685.h"
#include "a4950.h"
#include <string.h>
#include <stdio.h>

extern UART_HandleTypeDef huart4;   // CubeMX 生成
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;
extern I2C_HandleTypeDef hi2c1;     // PCA9685 使用的 I2C

/* ================== 电机轴绑定 ================== */
#define MOTOR_AXIS_COUNT 3
static UART_HandleTypeDef* motor_huart[MOTOR_AXIS_COUNT] = {
    &huart1, &huart2, &huart3
};

/* ================== 电机运行参数（可动态修改） ================== */
static uint8_t  motor_accel = 100;        // 默认加速度
static uint16_t motor_max_speed = 1000;   // 默认最高转速 (RPM)

/* ================== 舵机角度缓存（用于 STATUS 上报） ================== */
static float servo_angle[4] = {90.0f, 90.0f, 90.0f, 90.0f};

/* ================== 外部函数声明 ================== */
extern void PD42S1_AbsoluteMove(UART_HandleTypeDef *huart, int32_t abs_position);
extern void PD42S1_AbsoluteMoveEx(UART_HandleTypeDef *huart, int32_t abs_position, uint8_t accel, uint16_t max_speed);
extern void PD42S1_AbsoluteMove_E1(UART_HandleTypeDef *huart, uint8_t direction, uint8_t accel, uint16_t speed_rpm, uint32_t abs_pos);
extern int32_t PD42S1_ReadPosition(UART_HandleTypeDef *huart);

/* ================== 环形缓冲区 ================== */
#define RX_BUF_SIZE 128
static uint8_t rx_buf[RX_BUF_SIZE];
static volatile uint16_t rx_head = 0;
static volatile uint16_t rx_tail = 0;

/* 供中断调用：存入一个字节 */
void UART4_PushByte(uint8_t byte) {
    uint16_t next = (rx_head + 1) % RX_BUF_SIZE;
    if (next == rx_tail) {
        // 缓冲区满，丢弃（实际可记录错误）
        return;
    }
    rx_buf[rx_head] = byte;
    rx_head = next;
}

/* 从缓冲区取一个字节，非阻塞，返回1成功 */
static uint8_t buf_getc(uint8_t *c) {
    if (rx_head == rx_tail) return 0;
    *c = rx_buf[rx_tail];
    rx_tail = (rx_tail + 1) % RX_BUF_SIZE;
    return 1;
}

/* ================== HAL 中断回调处理 ================== */
static uint8_t rx_byte;  // 临时存放接收字节

// 启动一次单字节中断接收
static void UART4_StartRxIT(void) {
    HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
}

// 串口接收完成回调（在 stm32f4xx_it.c 中由 HAL_UART_IRQHandler 自动调用）
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == UART4) {
        UART4_PushByte(rx_byte);      // 存入环形缓冲区
        HAL_UART_Receive_IT(&huart4, &rx_byte, 1); // 立即重新使能接收
    }
}

void Protocol_Init(void) {
    UART4_StartRxIT();  // 启动串口4中断接收
}

/* ================== 应答函数 ================== */
static void send_response(const char *str) {
    HAL_UART_Transmit(&huart4, (uint8_t*)str, strlen(str), 100);
}

/* ================== 指令解析与执行 ================== */
#define CMD_LINE_SIZE 64
static char cmd_line[CMD_LINE_SIZE];
static uint8_t cmd_len = 0;

static void process_command(char *cmd) {
    // 去除尾部 '\r' 或 '\n'
    char *p = cmd;
    while (*p) {
        if (*p == '\r' || *p == '\n') {
            *p = '\0';
            break;
        }
        p++;
    }

    // ---- 1. MOVE <axis> <pos> ----
    if (strncmp(cmd, "MOVE ", 5) == 0) {
        int axis;
        int32_t pos;
        if (sscanf(cmd + 5, "%d %ld", &axis, &pos) == 2) {
            if (axis < 1 || axis > MOTOR_AXIS_COUNT) {
                send_response("ERR:Invalid axis\r\n");
                return;
            }
            // 使用可配置参数版本
            PD42S1_AbsoluteMoveEx(motor_huart[axis - 1], pos, motor_accel, motor_max_speed);
            send_response("OK\r\n");
        } else {
            send_response("ERR:Bad format\r\n");
        }
    }
    // ---- 2. MOVE_E1 <axis> <dir> <accel> <speed> <pos> ----
    else if (strncmp(cmd, "MOVE_E1 ", 8) == 0) {
        int axis, dir, accel, speed;
        int32_t pos;
        if (sscanf(cmd + 8, "%d %d %d %d %ld", &axis, &dir, &accel, &speed, &pos) == 5) {
            if (axis < 1 || axis > MOTOR_AXIS_COUNT) {
                send_response("ERR:Invalid axis\r\n");
                return;
            }
            if (dir != 0 && dir != 1) {
                send_response("ERR:Dir must be 0 or 1\r\n");
                return;
            }
            if (accel < 0 || accel > 200) {
                send_response("ERR:Accel 0-200\r\n");
                return;
            }
            if (speed < 0 || speed > 400) {
                send_response("ERR:Speed 0-400\r\n");
                return;
            }
            PD42S1_AbsoluteMove_E1(motor_huart[axis - 1],
                                   (uint8_t)dir,
                                   (uint8_t)accel,
                                   (uint16_t)speed,
                                   (uint32_t)pos);
            send_response("OK\r\n");
        } else {
            send_response("ERR:Bad format\r\n");
        }
    }
    // ---- 3. SPEED <accel> <rpm> ----
    else if (strncmp(cmd, "SPEED ", 6) == 0) {
        int accel, rpm;
        if (sscanf(cmd + 6, "%d %d", &accel, &rpm) == 2) {
            if (accel < 0 || accel > 200 || rpm < 0 || rpm > 6000) {
                send_response("ERR:Value out of range\r\n");
                return;
            }
            motor_accel = (uint8_t)accel;
            motor_max_speed = (uint16_t)rpm;
            send_response("OK\r\n");
        } else {
            send_response("ERR:Bad format\r\n");
        }
    }
    // ---- 4. REL <num> <0/1> ----
    else if (strncmp(cmd, "REL ", 4) == 0) {
        int num, state;
        if (sscanf(cmd + 4, "%d %d", &num, &state) == 2) {
            if (num < 1 || num > 8) {
                send_response("ERR:Relay num 1-8\r\n");
                return;
            }
            if (state != 0 && state != 1) {
                send_response("ERR:State must be 0 or 1\r\n");
                return;
            }
            Relay_Set(num, state);
            send_response("OK\r\n");
        } else {
            send_response("ERR:Bad format\r\n");
        }
    }
    // ---- 5. SERVO <num> <angle> ----
    else if (strncmp(cmd, "SERVO ", 6) == 0) {
        int num;
        float angle;
        if (sscanf(cmd + 6, "%d %f", &num, &angle) == 2) {
            if (num < 1 || num > 4) {
                send_response("ERR:Servo num 1-4\r\n");
                return;
            }
            if (angle < 0.0f || angle > 180.0f) {
                send_response("ERR:Angle 0-180\r\n");
                return;
            }
            servo_angle[num - 1] = angle;
            PCA9685_SetServoAngle(&hi2c1, (uint8_t)(num - 1), angle);
            send_response("OK\r\n");
        } else {
            send_response("ERR:Bad format\r\n");
        }
    }
    // ---- 6. SERVOALL <a1> <a2> <a3> ----
    else if (strncmp(cmd, "SERVOALL ", 9) == 0) {
        float a1, a2, a3;
        if (sscanf(cmd + 9, "%f %f %f", &a1, &a2, &a3) == 3) {
            if (a1 < 0 || a1 > 180 || a2 < 0 || a2 > 180 || a3 < 0 || a3 > 180) {
                send_response("ERR:Angle 0-180\r\n");
                return;
            }
            servo_angle[0] = a1;
            servo_angle[1] = a2;
            servo_angle[2] = a3;
            PCA9685_SetServoAngles(&hi2c1, a1, a2, a3);
            send_response("OK\r\n");
        } else {
            send_response("ERR:Bad format\r\n");
        }
    }
    // ---- 7. MOTOR <num> <dir> ----
    else if (strncmp(cmd, "MOTOR ", 6) == 0) {
        int motor;
        int dir_val;
        if (sscanf(cmd + 6, "%d %d", &motor, &dir_val) == 2) {
            if (motor < 1 || motor > A4950_MOTOR_COUNT) {
                send_response("ERR:Motor num 1-5\r\n");
                return;
            }
            if (dir_val != 1 && dir_val != 0 && dir_val != -1) {
                send_response("ERR:Dir must be 1,0,-1\r\n");
                return;
            }
            A4950_SetMotor((uint8_t)motor, (int8_t)dir_val);
            send_response("OK\r\n");
        } else {
            send_response("ERR:Bad format\r\n");
        }
    }
    // ---- 8. STATUS ----
    else if (strcmp(cmd, "STATUS") == 0) {
        char buf[256];
        // 读取三个电机位置（阻塞，注意电机不响应时会超时）
        int32_t pos1 = PD42S1_ReadPosition(&huart1);
        int32_t pos2 = PD42S1_ReadPosition(&huart2);
        int32_t pos3 = PD42S1_ReadPosition(&huart3);
        uint8_t rel = Relay_GetAll();
        sprintf(buf, "POS1:%ld,POS2:%ld,POS3:%ld,REL:%d%d%d%d%d%d%d%d,SERVO:%.1f,%.1f,%.1f,%.1f,MOTOR:%d,%d,%d,%d,%d\r\n",
                (long)pos1, (long)pos2, (long)pos3,
                (rel>>0)&1, (rel>>1)&1, (rel>>2)&1, (rel>>3)&1,
                (rel>>4)&1, (rel>>5)&1, (rel>>6)&1, (rel>>7)&1,
                servo_angle[0], servo_angle[1], servo_angle[2], servo_angle[3],
                A4950_GetMotorDir(1), A4950_GetMotorDir(2), A4950_GetMotorDir(3),
                A4950_GetMotorDir(4), A4950_GetMotorDir(5));
        send_response(buf);
    }
    // ---- 9. STOP ----
    else if (strcmp(cmd, "STOP") == 0) {
        // TODO: 发送停止指令给驱动器（如果支持）
        send_response("OK\r\n");
    }
    // ---- 10. HELP ----
    else if (strcmp(cmd, "HELP") == 0) {
        send_response("MOVE <axis> <pos>\r\n"
                      "MOVE_E1 <axis> <dir> <accel> <speed> <pos>\r\n"
                      "SPEED <accel> <rpm>\r\n"
                      "REL <num> <0/1>\r\n"
                      "SERVO <num> <angle>\r\n"
                      "SERVOALL <a1> <a2> <a3>\r\n"
                      "MOTOR <num> <dir>\r\n"
                      "STATUS\r\n"
                      "STOP\r\n"
                      "HELP\r\n");
    }
    else {
        send_response("ERR:Unknown command\r\n");
    }
}

void Protocol_Process(void) {
    uint8_t ch;
    while (buf_getc(&ch)) {
        if (ch == '\r' || ch == '\n') {
            if (cmd_len > 0) {
                cmd_line[cmd_len] = '\0';
                process_command(cmd_line);
                cmd_len = 0;
            }
        } else {
            if (cmd_len < CMD_LINE_SIZE - 1) {
                cmd_line[cmd_len++] = ch;
            }
            // 超过长度忽略
        }
    }
}
