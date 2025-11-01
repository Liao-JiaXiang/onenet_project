#ifndef __KEY_H
#define __KEY_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "gpio.h"



// 按键状态枚举
typedef enum {
  KEY_RELEASED = 0,     // 按键释放状态
  KEY_PRESSED,          // 按键按下状态
  KEY_LONG_PRESSED      // 按键长按状态
} key_state_t;

// 按键事件类型枚举
typedef enum {
  KEY_EVENT_CLICK = 0,     // 点击事件
  KEY_EVENT_LONG_PRESS     // 长按事件
} key_event_t;

// 按键信息结构体
typedef struct {
  uint16_t pin;            // 按键引脚号
  GPIO_TypeDef* port;      // 按键GPIO端口
  key_state_t state;       // 按键当前状态
  uint8_t stable_count;    // 稳定状态计数器，用于消抖处理
  uint32_t press_time;     // 按下时间戳，用于长按检测
} key_info_t;


// 按键消抖相关常量
#define KEY_SCAN_INTERVAL   5    // 按键扫描间隔(ms)
#define KEY_STABLE_COUNT    4    // 稳定状态计数(20ms/5ms = 4次)
#define KEY_LONG_PRESS_TIME 1000 // 长按判定时间(ms)


void Key_Scan(void);

// 按键事件回调函数指针类型定义
typedef void (*key_callback_t)(key_event_t event);

// 设置按键事件回调函数
void set_key_callback(key_callback_t callback);





#ifdef __cplusplus
}
#endif

#endif /* __KEY_H */

