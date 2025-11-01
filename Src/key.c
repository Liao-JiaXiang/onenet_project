#include "key.h"
#include "oled.h"
#include "main.h"

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

// KEY1按键信息结构体
key_info_t key1_info = {key1_Pin, key1_GPIO_Port, KEY_RELEASED, 0, 0};

// 按键事件回调函数指针
static key_callback_t key_callback = NULL;


// 设置按键事件回调函数
void set_key_callback(key_callback_t callback)
{
    key_callback = callback;
}

// 按键扫描处理函数
void Key_Scan(void)
{
    uint32_t current_time = HAL_GetTick();
    
    // 处理KEY1
    if(HAL_GPIO_ReadPin(key1_info.port, key1_info.pin) == GPIO_PIN_RESET)  // 按键按下
    {
        if(key1_info.state == KEY_RELEASED)
        {
            key1_info.stable_count++;
            if(key1_info.stable_count >= KEY_STABLE_COUNT)
            {
                key1_info.state = KEY_PRESSED;
                key1_info.stable_count = 0;
                key1_info.press_time = current_time;  // 记录按下时间
                
                // 调用回调函数通知点击事件
                if(key_callback != NULL)
                {
                    key_callback(KEY_EVENT_CLICK);
                }
            }
        }
        else if(key1_info.state == KEY_PRESSED)
        {
            // 检查是否达到长按时间
            if((current_time - key1_info.press_time) >= KEY_LONG_PRESS_TIME)
            {
                key1_info.state = KEY_LONG_PRESSED;
                
                // 调用回调函数通知长按事件
                if(key_callback != NULL)
                {
                    key_callback(KEY_EVENT_LONG_PRESS);
                }
            }
        }
        else
        {
            key1_info.stable_count = 0;  // 重置计数
        }
    }
    else  // 按键释放
    {
        if(key1_info.state == KEY_PRESSED || key1_info.state == KEY_LONG_PRESSED)
        {
            key1_info.stable_count++;
            if(key1_info.stable_count >= KEY_STABLE_COUNT)
            {
                key1_info.state = KEY_RELEASED;
                key1_info.stable_count = 0;
                key1_info.press_time = 0;  // 清除按下时间
            }
        }
        else
        {
            key1_info.stable_count = 0;  // 重置计数
            key1_info.press_time = 0;    // 清除按下时间
        }
    }
}

/* USER CODE END 0 */