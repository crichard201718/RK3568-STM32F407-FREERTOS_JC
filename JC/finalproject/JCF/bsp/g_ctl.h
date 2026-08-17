#ifndef _G_CTL_H_
#define _G_CTL_H_

#include "mymain.h"

struct keys {
    uint8_t age;              // 消抖计数器（按下与松开共用）
    uint8_t press;            // 稳定按下状态（1:按下, 0:释放）
    uint8_t flag;             // 事件标志：0=无事件，1=单击，2=长按，3=双击
    uint8_t long_triggered;   // 本次按下是否已触发过长按
    uint32_t press_tick;      // 稳定按下的时刻（ms）
    uint32_t release_tick;    // 稳定释放的时刻（ms）
    uint8_t click_count;      // 双击窗口内的点击次数
    uint8_t click_pending;    // 是否有待处理的单击事件（释放后等待双击窗口超时）
};

void g_ctl_func(GPIO_TypeDef *hgpio, uint16_t pin , GPIO_PinState level);
void key_process(void);

#endif
