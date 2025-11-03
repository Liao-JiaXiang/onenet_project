/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
// #include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "DHT11.h"
#include "oled.h"
//#include "esp01.h"
#include "key.h"
// #include "servo.h"
#include <string.h>
#include "esp8266.h"
#include "onenet.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// 定义一个字节的接收缓冲区
uint8_t uart2_rx_byte;

// KEY1按键计数变量
uint32_t key1_count = 0;

// 温湿度变量，供ONENET模块使用
int temp = 0, humi = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


// 显示温湿度数据
void Display_Temp_Humi(uint8_t temp, uint8_t humi)
{
	// 更新湿度值
	OLED_ShowNum(48, 2, humi, 2, 12, 0);
	// 更新温度值
	OLED_ShowNum(48, 4, temp, 2, 12, 0);
}

//// ESP01连接测试函数
//void Test_ESP01_Connection(void)
//{
//    // 测试ESP01模块连接
//    ESP01_Test_Connection();
//}


//// 显示ESP01返回的数据
//void Display_ESP01_Response(void)
//{
//    // 获取ESP01模块返回的数据
//    char* response = ESP01_Get_Response();
//    uint16_t response_len = ESP01_Get_Response_Length();
//    
//    // 清除之前显示的内容(使用空格覆盖第7行)
//    OLED_ShowString(0, 0, "                    ", 12, 0); // 20个空格
//    
//    // 显示响应数据(最多显示20个字符，防止超出屏幕范围)
//    if(response_len > 0) {
//        char display_str[21] = {0};  // 20个字符 + 1个结束符
//        uint16_t copy_len = (response_len < 20) ? response_len : 20;
//        strncpy(display_str, response, copy_len);
//        display_str[copy_len] = '\0';  // 确保字符串结束
//        OLED_ShowString(0, 0, display_str, 12, 0);
//    }
//}

// 显示KEY1按键计数值
void Display_Key1_Count(void)
{
    // 在第6行显示"KEY1 Count:"和计数值
    OLED_ShowString(0, 6, "KEY1 Count:", 12, 0);
    OLED_ShowNum(72, 6, key1_count, 5, 12, 0);  // 显示5位数字
}

// 按键事件处理回调函数
void key_event_callback(key_event_t event)
{
    switch(event)
    {
        case KEY_EVENT_CLICK:
            // 点击事件处理
            key1_count++;
            Display_Key1_Count();
            break;
            
        case KEY_EVENT_LONG_PRESS:
            // 长按事件处理
            key1_count = 0;  // 长按清零计数
            Display_Key1_Count();
            break;
            
        default:
            break;
    }
}


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
//  MX_TIM3_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  
	OLED_Init();                           
	OLED_Clear();                         
	
	// 初始化显示内容
	// OLED_ShowString(0, 0, "DHT11 Sensor", 12, 0);
	OLED_ShowString(0, 2, "Humi:", 12, 0);
	OLED_ShowString(72, 2, "%RH", 12, 0);
	OLED_ShowString(0, 4, "Temp:", 12, 0);
	OLED_ShowString(72, 4, "C", 12, 0);
	
	// 初始化ESP01模块
//	ESP01_Init();
	
	// 设置按键事件回调函数
	set_key_callback(key_event_callback);
	// 初始化显示KEY1计数值
	Display_Key1_Count();
	
	// 启动串口2接收中断
	HAL_UART_Receive_IT(&huart2, &uart2_rx_byte, 1);


	OLED_ShowString(0, 0, "                    ", 12, 0); // 20个空格
	OLED_ShowString(0, 0, "esp8266 initing", 12, 0); 
	ESP8266_Init();
	while(OneNet_DevLink())
	{
		OLED_ShowString(0, 0, "                    ", 12, 0); // 20个空格
		OLED_ShowString(0, 0, "OneNETconnetting", 12, 0); 
	}
	OLED_ShowString(0, 0, "                    ", 12, 0); // 20个空格
	OLED_ShowString(0, 0, "OneNET OK", 12, 0); 
	
	//	OneNET_Subscribe();//本项目不需要订阅
	

	
	// // 启动TIM3 PWM输出
	// HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
	// // 设置舵机初始角度(档位0)
	// Set_Servo_Angle(servo_angle_level);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint8_t display_error = 0; // 标志位，0表示正常显示，1表示显示错误
  uint32_t key_scan_tick = 0;
  uint32_t dht11_update_tick = 0;
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    // 每5ms执行一次按键扫描
    if(HAL_GetTick() - key_scan_tick > KEY_SCAN_INTERVAL)
    {
      key_scan_tick = HAL_GetTick();
      Key_Scan();
    }
    
    // 每1000ms读取一次DHT11数据
    if(HAL_GetTick() - dht11_update_tick > 1000)
    {
      dht11_update_tick = HAL_GetTick();
      
      // 读取DHT11数据
      uint8_t local_temp, local_humi;
      if(DHT11_Read_Data(&local_temp, &local_humi) == 0)  // 读取成功
      {
        // 更新全局变量供ONENET模块使用
        temp = local_temp;
        humi = local_humi;
        
        // 如果之前显示错误，需要恢复显示正常界面
        if(display_error) {
          // 初始化显示内容
          OLED_Clear();
          // OLED_ShowString(0, 0, "DHT11 Sensor", 12, 0);
          OLED_ShowString(0, 2, "Humi:", 12, 0);
          OLED_ShowString(72, 2, "%RH", 12, 0);
          OLED_ShowString(0, 4, "Temp:", 12, 0);
          OLED_ShowString(72, 4, "C", 12, 0);
          display_error = 0; // 更新显示状态
        }
        
        // 显示温湿度数据
        Display_Temp_Humi(temp, humi);
		OneNet_SendData();
      }
      else
      {
        // 只在第一次读取失败时清屏并显示错误信息
        if(!display_error) {
          // OLED_Clear();
          // // 读取失败，显示错误信息
          // OLED_ShowString(0, 0, "DHT11 Error!", 12, 0);
          // OLED_ShowString(0, 2, "Read Failed", 12, 0);
          // display_error = 1; // 更新显示状态
        }
      }
      HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_13);
    }
    HAL_Delay(5);

  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/**
  * @brief  Rx Transfer completed callback
  * @param  huart: UART handle
  * @retval None
  */


//void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
//{
//  if(huart->Instance == USART2)
//  {
//    // 调用ESP01模块的接收回调函数
//     ESP01_UART_RxCpltCallback(huart);
//    
//    // 重新启动接收中断，使用正确的接收缓冲区
//    HAL_UART_Receive_IT(&huart2, &uart2_rx_byte, 1);
//  }
//}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
