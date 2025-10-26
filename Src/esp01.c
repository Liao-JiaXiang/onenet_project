#include "esp01.h"
#include "usart.h"
#include "stdio.h"
#include "string.h"

// 定义接收缓冲区
#define ESP01_BUFFER_SIZE 256
char esp01_rx_buffer[ESP01_BUFFER_SIZE];
uint16_t esp01_rx_index = 0;

// 定义超时时间
#define ESP01_TIMEOUT 1000

// 响应标志位
volatile uint8_t esp01_response_received = 0;

/**
 * @brief  ESP01模块初始化
 * @param  无
 * @retval 无
 */
void ESP01_Init(void)
{
    // 清空接收缓冲区
    memset(esp01_rx_buffer, 0, ESP01_BUFFER_SIZE);
    esp01_rx_index = 0;
    
    // 初始化完成后可以发送AT测试命令
    ESP01_Send_Cmd("AT\r\n", 100);
}

/**
 * @brief  发送AT指令并等待响应
 * @param  cmd: AT指令字符串
 * @param  timeout: 超时时间(ms)
 * @retval 无
 */
void ESP01_Send_Cmd(char* cmd, uint16_t timeout)
{
    // 清空接收缓冲区
    memset(esp01_rx_buffer, 0, ESP01_BUFFER_SIZE);
    esp01_rx_index = 0;
    esp01_response_received = 0;
    
    // 通过串口2发送AT指令
    HAL_UART_Transmit(&huart2, (uint8_t*)cmd, strlen(cmd), HAL_MAX_DELAY);
    
    // 等待响应或超时
    uint32_t start_time = HAL_GetTick();
    while ((HAL_GetTick() - start_time) < timeout && !esp01_response_received)
    {
        // 等待接收完成
        HAL_Delay(10);
    }
    
    // 显示接收到的响应（调试用）
    if (esp01_rx_index > 0) {
        // 在实际应用中，可以将响应显示在OLED上或通过串口转发到PC
    }
}

/**
 * @brief  测试ESP01模块连接
 * @param  无
 * @retval 无
 */
void ESP01_Test_Connection(void)
{
    // 发送基本的AT指令测试模块是否响应
    ESP01_Send_Cmd("AT\r\n", 2000);
    // HAL_Delay(500);
    
    // // 检查版本信息
    // ESP01_Send_Cmd("AT+GMR\r\n", 1000);
    // HAL_Delay(500);
    
    // // 检查WiFi连接状态
    // ESP01_Send_Cmd("AT+CIFSR\r\n", 1000);
    // HAL_Delay(500);
    
    // // 检查WiFi模式
    // ESP01_Send_Cmd("AT+CWMODE?\r\n", 1000);
    // HAL_Delay(500);
    
    // // 检查连接的WiFi列表
    // ESP01_Send_Cmd("AT+CWLAP\r\n", 3000);
    // HAL_Delay(1000);
}

/**
 * @brief  连接WiFi网络
 * @param  ssid: WiFi名称
 * @param  password: WiFi密码
 * @retval 无
 */
void ESP01_Connect_WiFi(char* ssid, char* password)
{
    char cmd[128];
    
    // 设置WiFi模式为Station模式
    ESP01_Send_Cmd("AT+CWMODE=1\r\n", 1000);
    
    // 连接WiFi网络
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, password);
    ESP01_Send_Cmd(cmd, 5000);  // 连接WiFi可能需要较长时间
}

/**
 * @brief  连接服务器
 * @param  ip: 服务器IP地址
 * @param  port: 服务器端口号
 * @retval 无
 */
void ESP01_Connect_Server(char* ip, uint16_t port)
{
    char cmd[128];
    
    // 建立TCP连接
    sprintf(cmd, "AT+CIPSTART=\"TCP\",\"%s\",%d\r\n", ip, port);
    ESP01_Send_Cmd(cmd, 3000);
}

/**
 * @brief  串口接收中断回调函数
 * @param  huart: UART句柄
 * @retval 无
 */
void ESP01_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    uint8_t received_byte;
    
    if(huart->Instance == USART2)
    {
        // 获取接收到的数据
        received_byte = huart->pRxBuffPtr[0];
        
        // 将接收到的数据存储到缓冲区
        if(esp01_rx_index < ESP01_BUFFER_SIZE - 1)
        {
            esp01_rx_buffer[esp01_rx_index++] = received_byte;
            
            // 检查是否接收到完整的响应（以换行符结尾）
            if(received_byte == '\n')
            {
                esp01_response_received = 1;
                // 添加字符串结束符
                esp01_rx_buffer[esp01_rx_index] = '\0';
            }
        }
        else
        {
            // 缓冲区满，重置索引
            esp01_rx_index = 0;
            esp01_response_received = 0;
        }
        
        // 重新启动接收中断
        HAL_UART_Receive_IT(&huart2, &huart->pRxBuffPtr[0], 1);
    }
}

/**
 * @brief  发送数据
 * @param  data: 要发送的数据
 * @retval 无
 */
void ESP01_Send_Data(char* data)
{
    char cmd[32];
    int len = strlen(data);
    
    // 发送数据长度
    sprintf(cmd, "AT+CIPSEND=%d\r\n", len);
    ESP01_Send_Cmd(cmd, 1000);
    
    // 等待发送提示符
    HAL_Delay(100);
    
    // 发送实际数据
    ESP01_Send_Cmd(data, 1000);
}

/**
 * @brief  获取ESP01模块返回的响应数据
 * @param  无
 * @retval 指向响应数据缓冲区的指针
 */
char* ESP01_Get_Response(void)
{
    return esp01_rx_buffer;
}

/**
 * @brief  获取ESP01模块返回的响应数据长度
 * @param  无
 * @retval 响应数据长度
 */
uint16_t ESP01_Get_Response_Length(void)
{
    return esp01_rx_index;
}