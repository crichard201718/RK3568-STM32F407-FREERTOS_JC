#include "g_ctl.h"
//输出控制 PD8-PD15

// 按键硬件定义：PE3 -> 按键1，PE4 -> 按键2
#define KEY1_PORT   GPIOE
#define KEY1_PIN    GPIO_PIN_3
#define KEY2_PORT   GPIOE
#define KEY2_PIN    GPIO_PIN_4

// 消抖及时间参数（毫秒）
#define DEBOUNCE_TIME       10      // 消抖时间
#define LONG_PRESS_TIME     1000    // 长按判定时间
#define DOUBLE_CLICK_TIME   400     // 双击间隔窗口

struct keys key[3] = {0};    // key[1] 对应 PE3, key[2] 对应 PE4

/**
 * @brief 按键处理函数，每 1ms 调用一次
 * @note  使用 HAL_GetTick() 获取系统节拍（1ms单位）
 */
void key_process(void)
{
    uint32_t now = HAL_GetTick();

    for (uint8_t i = 1; i <= 2; i++)
    {
        // 1. 读取当前物理电平（按下为低电平，故取反）
        uint8_t raw;
        if (i == 1)
            raw = (HAL_GPIO_ReadPin(KEY1_PORT, KEY1_PIN) == 0) ? 1 : 0;
        else
            raw = (HAL_GPIO_ReadPin(KEY2_PORT, KEY2_PIN) == 0) ? 1 : 0;

        // 2. 消抖处理（按下与松开双向消抖）
        if (raw != key[i].press)
        {
            key[i].age++;
            if (key[i].age >= DEBOUNCE_TIME)
            {
                // 电平稳定改变
                key[i].press = raw;
                key[i].age = 0;

                if (raw == 1)   // 稳定按下
                {
                    key[i].press_tick = now;
                    key[i].long_triggered = 0;

                    if (key[i].click_pending)
                    {
                        // 在双击窗口内再次按下，增加点击次数并取消待处理单击
                        key[i].click_count++;
                        key[i].click_pending = 0;
                    }
                    else
                    {
                        key[i].click_count = 1;
                    }
                }
                else            // 稳定释放
                {
                    key[i].release_tick = now;
                    uint32_t hold = now - key[i].press_tick;

                    // 如果已达到长按阈值，不再生成短按/双击（长按事件已在按住期间产生）
                    if (hold < LONG_PRESS_TIME)
                    {
                        // 短按处理：不立即触发，进入待处理状态
                        key[i].click_pending = 1;
                        // click_count 已在按下时赋值，此处不改变
                    }
                    // 长按情况：不设置 pending，结束即可
                }
            }
        }
        else
        {
            key[i].age = 0;     // 电平未变，清空消抖计数器
        }

        // 3. 长按检测（按住期间持续检测，一旦超时且未触发即生成事件）
        if (key[i].press && !key[i].long_triggered)
        {
            if ((now - key[i].press_tick) >= LONG_PRESS_TIME)
            {
                key[i].flag = 2;                // 长按事件
                key[i].long_triggered = 1;
            }
        }

        // 4. 双击/单击超时判决（释放后等待窗口结束）
        if (!key[i].press && key[i].click_pending)
        {
            if ((now - key[i].release_tick) >= DOUBLE_CLICK_TIME)
            {
                if (key[i].click_count >= 2)
                    key[i].flag = 3;            // 双击事件
                else
                    key[i].flag = 1;            // 单击事件

                key[i].click_pending = 0;
                key[i].click_count = 0;
            }
        }
    }
}

void g_ctl_func(GPIO_TypeDef *hgpio, uint16_t pin , GPIO_PinState level)
{
    HAL_GPIO_WritePin(hgpio,pin,level);
}

//if (key[1].flag) {
//    if (key[1].flag == 1) { /* 按键1单击 */ }
//    else if (key[1].flag == 2) { /* 按键1长按 */ }
//    else if (key[1].flag == 3) { /* 按键1双击 */ }
//    key[1].flag = 0;  // 清除事件标志
//}
