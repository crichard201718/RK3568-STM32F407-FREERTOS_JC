/**
 * @file    myusart.c
 * @brief   STM32F407VET6 串口驱动实现（多串口支持）
 * @note    所有操作均基于传入的 UART 句柄
 */
 
//使用示例
//#include "myusart.h"
//// 假设 CubeMX 已生成 huart1 和 huart2
//extern UART_HandleTypeDef huart1;
//extern UART_HandleTypeDef huart2;

//int main(void)
//{
//    HAL_Init();
//    SystemClock_Config();
//    MX_GPIO_Init();
//    MX_USART1_UART_Init();
//    MX_USART2_UART_Init();

//    // 阻塞发送字符串到 USART1
//    MYUSART_TransmitString(&huart1, "Hello USART1!\r\n");

//    // 中断发送字节数组到 USART2（非阻塞）
//    uint8_t data[] = {0xAA, 0xBB, 0xCC};
//    HAL_StatusTypeDef ret = MYUSART_TransmitHex_IT(&huart2, data, sizeof(data));
//    if (ret == HAL_BUSY) {
//        // USART2 发送器正忙，稍后重试或放入队列
//    }

//    while (1) { }
//}


#include "myusart.h"

/* ===================== 阻塞式发送 ===================== */

/**
 * @brief  阻塞发送指定长度字节
 * @param  huart   : UART 句柄
 * @param  pData   : 数据缓冲区
 * @param  Size    : 字节数
 * @param  Timeout : 超时时间（ms）
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef MYUSART_Transmit(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size, uint32_t Timeout)
{
    if (huart == NULL) return HAL_ERROR;
    return HAL_UART_Transmit(huart, pData, Size, Timeout);
}

/**
 * @brief  阻塞发送字符串（以 '\0' 结尾）
 * @param  huart : UART 句柄
 * @param  str   : 字符串指针
 */
void MYUSART_TransmitString(UART_HandleTypeDef *huart, char *str)
{
    if (huart == NULL || str == NULL) return;
    uint16_t len = 0;
    while (str[len] != '\0') len++;
    HAL_UART_Transmit(huart, (uint8_t *)str, len, HAL_MAX_DELAY);
}

/**
 * @brief  阻塞发送十六进制字节流
 * @param  huart   : UART 句柄
 * @param  hexData : 字节数组
 * @param  len     : 字节长度
 */
void MYUSART_TransmitHex(UART_HandleTypeDef *huart, uint8_t *hexData, uint16_t len)
{
    if (huart == NULL || hexData == NULL) return;
    HAL_UART_Transmit(huart, hexData, len, HAL_MAX_DELAY);
}

/* ===================== 中断式发送（非阻塞） ===================== */

/**
 * @brief  中断方式发送指定长度字节（非阻塞）
 * @param  huart : UART 句柄
 * @param  pData : 数据缓冲区
 * @param  Size  : 字节数
 * @retval HAL_OK  : 发送已启动
 *         HAL_BUSY : 发送器忙，需等待
 *         HAL_ERROR: 句柄无效
 */
HAL_StatusTypeDef MYUSART_Transmit_IT(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size)
{
    if (huart == NULL) return HAL_ERROR;

    if (HAL_UART_GetState(huart) != HAL_UART_STATE_READY)
        return HAL_BUSY;

    return HAL_UART_Transmit_IT(huart, pData, Size);
}

/**
 * @brief  中断方式发送字符串（非阻塞）
 * @param  huart : UART 句柄
 * @param  str   : 字符串指针
 * @retval HAL_OK / HAL_BUSY / HAL_ERROR
 */
HAL_StatusTypeDef MYUSART_TransmitString_IT(UART_HandleTypeDef *huart, char *str)
{
    if (huart == NULL || str == NULL) return HAL_ERROR;

    uint16_t len = 0;
    while (str[len] != '\0') len++;

    if (HAL_UART_GetState(huart) != HAL_UART_STATE_READY)
        return HAL_BUSY;

    return HAL_UART_Transmit_IT(huart, (uint8_t *)str, len);
}

/**
 * @brief  中断方式发送十六进制字节流（非阻塞）
 * @param  huart   : UART 句柄
 * @param  hexData : 字节数组
 * @param  len     : 字节长度
 * @retval HAL_OK / HAL_BUSY / HAL_ERROR
 */
HAL_StatusTypeDef MYUSART_TransmitHex_IT(UART_HandleTypeDef *huart, uint8_t *hexData, uint16_t len)
{
    return MYUSART_Transmit_IT(huart, hexData, len);
}

#include "stm32f4xx_hal.h"  // 根据你的工程修改头文件

///**
// * @brief  PD42S1步进电机控制器绝对位置模式控制指令发送函数
// * @param  abs_position: 目标绝对位置（单位：脉冲，51200脉冲=1圈，正负自动控制方向）
// * @note   - 加速度固定为100（协议范围0~200）
// * @note   - 最高速度固定为1000 RPM（协议范围0~6000 RPM）
// * @note   - 帧格式：C5 01 F2 [方向] [加速度] [速度] [绝对位置] [校验码] 5C
// */
//void PD42S1_AbsoluteMove(UART_HandleTypeDef *huart, int32_t abs_position)
//{
//    uint8_t tx_buf[13];          // 帧总长度固定为13字节
//    uint8_t checksum = 0;
//    uint32_t position_val;
//    uint8_t direction;

//    // -------------------------- 1. 处理方向与位置 --------------------------
//    if (abs_position >= 0)
//    {
//        direction = 0x00;       // 正转
//        position_val = (uint32_t)abs_position;
//    }
//    else
//    {
//        direction = 0x01;       // 反转
//        position_val = (uint32_t)(-abs_position); // 取绝对值作为位置值
//    }

//    // -------------------------- 2. 填充固定帧数据 --------------------------
//    tx_buf[0] = 0xC5;            // 帧头
//    tx_buf[1] = 0x01;            // 从机地址（固定为0x01）
//    tx_buf[2] = 0xF2;            // 功能码（绝对位置模式，固定为0xF2）
//    tx_buf[3] = direction;       // 电机方向：0=正转，1=反转
//    tx_buf[4] = 0x64;            // 加减速：固定为100（0x64）
//    tx_buf[5] = 0x03;            // 速度高字节：1000 RPM → 0x03E8
//    tx_buf[6] = 0xE8;            // 速度低字节：1000 RPM → 0x03E8

//    // -------------------------- 3. 填充绝对位置（大端存储） --------------------------
//    // 协议要求：Byte5~Byte8为uint32_t类型绝对位置，高字节在前
//    tx_buf[7]  = (uint8_t)(position_val >> 24); // 最高字节
//    tx_buf[8]  = (uint8_t)(position_val >> 16); // 次高字节
//    tx_buf[9]  = (uint8_t)(position_val >> 8);  // 次低字节
//    tx_buf[10] = (uint8_t)(position_val);       // 最低字节

//    // -------------------------- 4. 计算校验码 --------------------------
//    // 校验规则：帧头~Byte8（共11字节）的和，取低8位
//    checksum = 0;
//    for (uint8_t i = 0; i < 11; i++)
//    {
//        checksum += tx_buf[i];
//    }
//    tx_buf[11] = checksum;       // 校验码
//    tx_buf[12] = 0x5C;           // 帧尾（固定为0x5C）

//    // -------------------------- 5. 串口发送 --------------------------
//    // 请根据你的实际串口修改句柄（如huart1/huart2）和超时时间
//    HAL_UART_Transmit(huart, tx_buf, 13, 100);
//}

/**
 * @brief  PD42S1 绝对位置移动（可配置加速度和最高速度）
 * @param  huart        : UART 句柄
 * @param  abs_position : 目标绝对位置 (脉冲)
 * @param  accel        : 加速度 (0~200)
 * @param  max_speed    : 最高速度 (RPM, 0~6000)
 */
void PD42S1_AbsoluteMoveEx(UART_HandleTypeDef *huart, int32_t abs_position,
                           uint8_t accel, uint16_t max_speed)
{
    uint8_t tx_buf[13];
    uint8_t checksum = 0;
    uint32_t position_val;
    uint8_t direction;

    if (abs_position >= 0) {
        direction = 0x00;
        position_val = (uint32_t)abs_position;
    } else {
        direction = 0x01;
        position_val = (uint32_t)(-abs_position);
    }

    tx_buf[0] = 0xC5;
    tx_buf[1] = 0x01;
    tx_buf[2] = 0xF2;
    tx_buf[3] = direction;
    tx_buf[4] = accel;               // 动态加速度
    tx_buf[5] = (uint8_t)(max_speed >> 8);   // 速度高字节
    tx_buf[6] = (uint8_t)(max_speed & 0xFF); // 速度低字节
    tx_buf[7]  = (uint8_t)(position_val >> 24);
    tx_buf[8]  = (uint8_t)(position_val >> 16);
    tx_buf[9]  = (uint8_t)(position_val >> 8);
    tx_buf[10] = (uint8_t)(position_val);

    checksum = 0;
    for (uint8_t i = 0; i < 11; i++) {
        checksum += tx_buf[i];
    }
    tx_buf[11] = checksum;
    tx_buf[12] = 0x5C;

    HAL_UART_Transmit(huart, tx_buf, 13, 100);
}

// 原函数也可以保留，调用新函数（兼容）
void PD42S1_AbsoluteMove(UART_HandleTypeDef *huart, int32_t abs_position) {
    PD42S1_AbsoluteMoveEx(huart, abs_position, 100, 1000);
}

/**
 * @brief  读取 PD42S1 电机实时位置（阻塞，超时 500ms）
 * @param  huart : UART 句柄
 * @return int32_t 当前位置（脉冲），通信失败返回 0x7FFFFFFF
 */
int32_t PD42S1_ReadPosition(UART_HandleTypeDef *huart)
{
    // 发送指令：C5 01 2A F0 5C
    uint8_t tx_cmd[] = {0xC5, 0x01, 0x2A, 0xF0, 0x5C};
    // 应答长度：10 字节
    uint8_t rx_buf[10] = {0};

    // 1. 发送读取指令
    HAL_StatusTypeDef ret = HAL_UART_Transmit(huart, tx_cmd, sizeof(tx_cmd), 100);
    if (ret != HAL_OK) {
        return 0x7FFFFFFF;  // 发送失败
    }

    // 2. 清空接收缓冲区（避免残存数据干扰）
    //    F4 系列 HAL 没有直接的 flush Rx 函数，可短暂延时后丢弃 DR
    //    或使用 HAL_UART_AbortReceive 后再重新配置。简单用 __HAL_UART_FLUSH_DRREGISTER
    __HAL_UART_FLUSH_DRREGISTER(huart);

    // 3. 接收 10 字节应答
    ret = HAL_UART_Receive(huart, rx_buf, 10, 500);
    if (ret != HAL_OK) {
        return 0x7FFFFFFF;  // 超时或接收失败
    }

    // 4. 验证帧格式
    if (rx_buf[0] != 0xC5 ||     // 帧头
        rx_buf[1] != 0x01 ||     // 从机地址
        rx_buf[2] != 0x2A)       // 功能码
    {
        return 0x7FFFFFFF;
    }

    // 5. 检查操作结果（Byte3）
    if (rx_buf[3] != 0x01)      // 0x01 表示成功
    {
        return 0x7FFFFFFF;
    }

    // 6. 提取位置（Byte4~Byte7，大端顺序）
    int32_t position = ((int32_t)rx_buf[4] << 24) |
                       ((int32_t)rx_buf[5] << 16) |
                       ((int32_t)rx_buf[6] << 8)  |
                       ((int32_t)rx_buf[7]);

    // 7. 可选：验证校验码（rx_buf[8]）和帧尾（rx_buf[9]），这里略

    return position;
}
