
/* Includes ------------------------------------------------------------------*/
#include "servo.h"
#include "tim.h"



// 设置舵机角度(档位0-9)
void Set_Servo_Angle(uint8_t level)
{
  // 舵机角度范围通常为0-180度
  // 对应的PWM脉冲宽度通常为0.5ms-2.5ms (周期20ms)
  // 即占空比范围为2.5%-12.5%
  // TIM3配置: Prescaler=71, Period=19999
  // 计算公式: Pulse = (0.5ms + level*(2.0ms/9)) * (72MHz/(71+1)) / 1000
  // 简化后: Pulse = 500 + level * 2000/9
  
  if(level > 9) level = 9;  // 限制在0-9范围内
  
  uint32_t pulse = 500 + (level * 2000U + 4) / 9;  // 四舍五入
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);  // 设置比较值
}
