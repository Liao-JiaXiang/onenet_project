#ifndef ESP01_H
#define ESP01_H

#include "main.h"

// 函数声明
void ESP01_Init(void);
void ESP01_Send_Cmd(char* cmd, uint16_t timeout);
void ESP01_Test_Connection(void);
void ESP01_Connect_WiFi(char* ssid, char* password);
void ESP01_Connect_Server(char* ip, uint16_t port);
void ESP01_Send_Data(char* data);
void ESP01_UART_RxCpltCallback(UART_HandleTypeDef *huart);

// 数据获取函数
char* ESP01_Get_Response(void);
uint16_t ESP01_Get_Response_Length(void);

#endif /* ESP01_H */
