/**
 * @file    myusart.h
 * @brief   STM32F407VET6 多串口驱动接口（阻塞/中断发送）
 * @note    所有函数均需传入有效的 UART_HandleTypeDef 指针
 */

#ifndef __MYUSART_H
#define __MYUSART_H

#include "mymain.h"

/* ---------- 阻塞式发送 ---------- */
HAL_StatusTypeDef MYUSART_Transmit(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size, uint32_t Timeout);
void              MYUSART_TransmitString(UART_HandleTypeDef *huart, char *str);
void              MYUSART_TransmitHex(UART_HandleTypeDef *huart, uint8_t *hexData, uint16_t len);

/* ---------- 中断式发送（非阻塞） ---------- */
HAL_StatusTypeDef MYUSART_Transmit_IT(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef MYUSART_TransmitString_IT(UART_HandleTypeDef *huart, char *str);
HAL_StatusTypeDef MYUSART_TransmitHex_IT(UART_HandleTypeDef *huart, uint8_t *hexData, uint16_t len);
void PD42S1_AbsoluteMove(UART_HandleTypeDef *huart,int32_t abs_position);

#endif /* __MYUSART_H */
