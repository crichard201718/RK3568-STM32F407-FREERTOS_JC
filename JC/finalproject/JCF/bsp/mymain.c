#include "mymain.h"

extern struct keys key[];

void test_func(void)
{
    if (key[1].flag == 1)
    {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6);

        // 定义 static 缓冲区，数据在整个程序生命周期内有效

//		static uint8_t data[] = {0xC5, 0x01, 0xF2, 0x00, 0x64, 0x00, 0x64, 0x00, 0x00, 0xC8, 0x00, 0x48, 0x5C};
//		
//        // 必须检查发送器是否 ready，防止前一次发送未结束就再次启动
//        if (HAL_UART_GetState(&huart1) == HAL_UART_STATE_READY)
//        {
//            HAL_UART_Transmit_IT(&huart1, data, sizeof(data));
//        }
//        // 如果忙，忽略本次请求或放入队列（这里选择忽略）
        PD42S1_AbsoluteMove(&huart1,51200);
        key[1].flag = 0;
    }
	if (key[2].flag == 1)
    {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_7);

//        // 定义 static 缓冲区，数据在整个程序生命周期内有效

//		static uint8_t data2[] = {0xC5, 0x01, 0xF2, 0x00, 0x64, 0x00, 0x64, 0x00, 0x07, 0xD0, 0x00, 0x57, 0x5C};
//		
//        // 必须检查发送器是否 ready，防止前一次发送未结束就再次启动
//        if (HAL_UART_GetState(&huart1) == HAL_UART_STATE_READY)
//        {
//            HAL_UART_Transmit_IT(&huart1, data2, sizeof(data2));
//        }
//        // 如果忙，忽略本次请求或放入队列（这里选择忽略）
        PD42S1_AbsoluteMove(&huart1,512000);
        key[2].flag = 0;
    }
}

static uint8_t func1_done = 0;   // 静态变量记忆是否已执行
//static uint8_t func2_done = 0;   
static uint8_t func3_done = 0;   
//static uint8_t func4_done = 0;   

void func1(void)
{
    if (!func1_done) {
        PD42S1_AbsoluteMove(&huart1,512000);
		PD42S1_AbsoluteMove(&huart2,512000);
		PD42S1_AbsoluteMove(&huart3,512000);
		HAL_Delay(2000);
		PD42S1_AbsoluteMove(&huart1,51200);
		PD42S1_AbsoluteMove(&huart2,51200);
		PD42S1_AbsoluteMove(&huart3,51200);
        func1_done = 1;
    }
}

void func2(void)
{
	
}

void func3(void)
{
	if (!func3_done) {
		PD42S1_AbsoluteMove(&huart6,512000);
		HAL_Delay(2000);
		PD42S1_AbsoluteMove(&huart6,51200);
		func3_done = 1;
    }
}

void func4(void)
{
	
}

/**
 * @brief  PD42S1 开环绝对位置控制（功能码 E1H）
 */
void PD42S1_AbsoluteMove_E1(UART_HandleTypeDef *huart,
                            uint8_t direction,
                            uint8_t accel,
                            uint16_t speed_rpm,
                            uint32_t abs_pos)
{
    uint8_t tx_buf[13];
    uint8_t checksum = 0;

    tx_buf[0] = 0xC5;
    tx_buf[1] = 0x01;
    tx_buf[2] = 0xE1;
    tx_buf[3] = direction;

    if (accel > 200) accel = 200;
    tx_buf[4] = accel;

    if (speed_rpm > 400) speed_rpm = 400;
    tx_buf[5] = (uint8_t)(speed_rpm >> 8);
    tx_buf[6] = (uint8_t)(speed_rpm & 0xFF);

    tx_buf[7]  = (uint8_t)(abs_pos >> 24);
    tx_buf[8]  = (uint8_t)(abs_pos >> 16);
    tx_buf[9]  = (uint8_t)(abs_pos >> 8);
    tx_buf[10] = (uint8_t)(abs_pos);

    checksum = 0;
    for (uint8_t i = 0; i < 11; i++) {
        checksum += tx_buf[i];
    }
    tx_buf[11] = checksum;
    tx_buf[12] = 0x5C;

    HAL_UART_Transmit(huart, tx_buf, 13, 100);
}

void setup(void) {
    Relay_Init();
    PCA9685_Init(&hi2c1);  // 舵机驱动
    A4950_Init();          // 直流电机
    Protocol_Init();       // 串口4协议
}

void loop(void) {
    test_func();          // 保留原有按键控制
    Protocol_Process();   // 处理上位机指令
}
