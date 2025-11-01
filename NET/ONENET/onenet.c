#include "main.h"
#include "esp8266.h"
#include "onenet.h"
#include "mqttkit.h"
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "cJSON.h"



/*============================ OneNET平台配置参数 ============================*/
#define PROID		"0f2k5BIcU9"          ///< 产品ID
#define AUTH_INFO	"version=2018-10-31&res=products%2F0f2k5BIcU9%2Fdevices%2Fbishe&et=1917057674&method=md5&sign=0Gk8G8RhNbYspiC%2ByXzgmg%3D%3D"  ///< 鉴权信息
#define DEVID		"bishe"               ///< 设备名称

/*============================ OneNET平台主题定义 ============================*/
#define ONENET_PROPERTY_POST_TOPIC "$sys/" PROID "/" DEVID "/thing/property/post"           ///< 属性上报主题
#define ONENET_PROPERTY_SET_TOPIC_FORMAT "$sys/%s/%s/thing/property/set"                    ///< 属性设置主题格式

/*============================ 外部变量声明 ============================*/
extern unsigned char esp8266_buf[ESP8266_BUF_SIZE];  ///< ESP8266接收缓冲区
extern int temp, humi;                               ///< 温湿度数据（全局变量）
extern UART_HandleTypeDef huart2;                    ///< UART2句柄


/**
 * @brief 与OneNET平台建立连接
 * 
 * 该函数使用MQTT协议与OneNET平台建立连接，通过发送CONNECT报文并等待平台响应来完成连接过程。
 * 
 * @param  void 无参数
 * @retval bool 连接结果
 * @retval 1 连接失败
 * @retval 0 连接成功
 * 
 * @note 连接成功后，设备可以在平台上进行数据交互
 */
_Bool OneNet_DevLink(void)
{
	
	MQTT_PACKET_STRUCTURE mqttPacket = {NULL, 0, 0, 0};					//协议包

	unsigned char *dataPtr;
	
	_Bool status = 1;
	
	if(MQTT_PacketConnect(PROID, AUTH_INFO, DEVID, 256, 1, MQTT_QOS_LEVEL0, NULL, NULL, 0, &mqttPacket) == 0)  //修改clean_session=1
	{
		
		ESP8266_SendData(mqttPacket._data, mqttPacket._len);	//上传平台
		
		dataPtr = ESP8266_GetIPD(250);	//等待平台响应
		if(dataPtr != NULL)
		{
			if(MQTT_UnPacketRecv(dataPtr) == MQTT_PKT_CONNACK)
			{
				switch(MQTT_UnPacketConnectAck(dataPtr))
				{
					case 0:status = 0;break;  //连接成功
					
					
					case 1:break;  //协议版本错误
					case 2:break;  //非法的客户端标识符
					case 3:break;  //服务器不可用
					case 4:break;  //错误的用户名或密码
					case 5:break;  //未授权
					
					default:break;
				}
			}
		}
		
		MQTT_DeleteBuffer(&mqttPacket);		//删包
	}
	
	return status;
	
}



/**
 * @brief 生成上传到OneNET平台的JSON数据
 * 
 * 该函数将获取到的温湿度数据转换为OneNET平台要求的JSON格式，
 * 包含温度、湿度和MQ2传感器数据。
 * 
 * @param  t_payload[out] 用于存储生成的JSON数据的缓冲区
 * @retval uint8_t JSON数据的实际长度
 * 
 * @note JSON格式示例：
 * {
 *   "id": "123",
 *   "version": "1.0",
 *   "params": {
 *     "temp": {"value": 25},
 *     "humi": {"value": 60},
 *     "mq2":  {"value": 200}
 *   }
 * }
 */
uint8_t OneNet_GenerateJsonData(char *t_payload)
{
	char json[]="{\"id\":\"123\",\"version\":\"1.0\",\"params\":{\"temp\":{\"value\":%d},\"humi\":{\"value\":%d},\"mq2\":{\"value\":%d}}}";  
	char t_json[256];  ///< JSON数据缓冲区(与buf数组大小保持一致)
	uint16_t json_len;  // JSON数据长度
	
	// 使用snprintf替代sprintf，提高安全性，避免缓冲区溢出
	// snprintf会自动在字符串末尾添加'\0'，并返回格式化字符串的长度(不包括'\0')
	json_len = snprintf(t_json, sizeof(t_json), json, temp, humi, 200);     
	
	// 检查是否发生截断
	if(json_len >= sizeof(t_json))
	{
		// 如果发生截断，返回0表示生成失败
		return 0;
	}
	
	// 将生成的JSON复制到输出参数
	memcpy(t_payload, t_json, json_len);     

	
    return json_len;	
}


/**
 * @brief 数据点上传组包
 * 
 * 该函数将准备好的数据封装成MQTT Publish报文，用于向OneNET平台上传数据。
 * 
 * @param  devid[in]        设备ID(可为空)
 * @param  send_len[in]     待发送数据的总长度
 * @param  type_bin_head[in] bin文件的消息头(本项目中未使用)
 * @param  type[in]         数据类型(本项目中未使用)
 * @param  mqttPacket[out]  MQTT协议包结构体指针
 * @retval uint8_t          封装结果
 * @retval 0                成功
 * @retval 1                失败
 * 
 * @note 该函数主要用于构建MQTT Publish报文头部信息
 */
uint8_t OneNet_PacketSaveData(const int8 *devid, int16 send_len, int8 *type_bin_head, uint8 type, MQTT_PACKET_STRUCTURE *mqttPacket)
{

	if(MQTT_PacketPublish(MQTT_PUBLISH_ID, ONENET_PROPERTY_POST_TOPIC, NULL, send_len, MQTT_QOS_LEVEL0, 0, 1, mqttPacket) == 0)  //Publish消息
	{
		return 0;
	}
	else
	{
		return 1;
	}
}

/**
 * @brief 上传数据到OneNET平台
 * 
 * 该函数负责将传感器数据打包并通过ESP8266模块上传到OneNET平台。
 * 主要步骤包括：生成JSON数据 -> 封装MQTT报文 -> 发送数据 -> 释放资源。
 * 
 * @param  void 无参数
 * @retval void 无返回值
 * 
 * @note 该函数会自动获取全局变量temp和humi的值作为传感器数据
 */
void OneNet_SendData(void)
{
	
	MQTT_PACKET_STRUCTURE mqttPacket = {NULL, 0, 0, 0};		//协议包
	
	char buf[256];              // JSON数据缓冲区
	short body_len = 0, i = 0;  // 数据长度和循环变量
	memset(buf, 0, sizeof(buf));    //清空buff
	body_len=OneNet_GenerateJsonData(buf);	// 生成JSON数据
	
	if(body_len)
	{
		
		if(OneNet_PacketSaveData(DEVID, body_len, NULL, 5, &mqttPacket) == 0)	// 封装MQTT Publish报文
		{
			
			// 将JSON数据附加到MQTT报文中
			for(; i < body_len; i++)
				mqttPacket._data[mqttPacket._len++] = buf[i];
			
			ESP8266_SendData(mqttPacket._data, mqttPacket._len);	// 通过ESP8266上传数据到平台
			
			MQTT_DeleteBuffer(&mqttPacket);	                        // 释放MQTT报文缓冲区
		}
	}
	
}



/**
 * @brief 订阅OneNET平台下发的命令
 * 
 * 该函数向OneNET平台发送订阅请求，订阅设备属性设置主题，
 * 以便接收平台下发的控制命令。
 * 
 * @param  void 无参数
 * @retval void 无返回值
 * 
 * @note 订阅的主题格式为：$sys/{product_id}/{device_name}/thing/property/set
 */
void OneNET_Subscribe(void)
{
	
	MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0, 0, 0};	// 协议包
	
	char topic_buf[128];           // 主题缓冲区
	const char *topic = topic_buf; // 主题指针
	
	// 构造订阅主题
	snprintf(topic_buf, sizeof(topic_buf), ONENET_PROPERTY_SET_TOPIC_FORMAT, PROID, DEVID);
	
	// 封装MQTT Subscribe报文
	if(MQTT_PacketSubscribe(MQTT_SUBSCRIBE_ID, MQTT_QOS_LEVEL0, &topic, 1, &mqtt_packet) == 0)
	{
		ESP8266_SendData(mqtt_packet._data, mqtt_packet._len);	// 向平台发送订阅请求
		
		MQTT_DeleteBuffer(&mqtt_packet);	                    // 释放MQTT报文缓冲区
	}

}

/**
 * @brief 处理OneNET平台下发的命令
 * 
 * 该函数解析并处理OneNET平台下发的命令数据，包括属性设置等操作。
 * 支持对接收到的MQTT Publish报文进行解析，并根据命令内容执行相应操作。
 * 
 * @param  cmd[in] 平台返回的数据指针
 * @retval void    无返回值
 * 
 * @note 目前主要处理风扇控制命令
 */
void OneNet_RevPro(unsigned char *cmd)
{
	
	MQTT_PACKET_STRUCTURE mqttPacket = {NULL, 0, 0, 0};	// 协议包
	
	char *req_payload = NULL;     // 请求载荷数据
	char *cmdid_topic = NULL;     // 命令ID主题
	
	unsigned char qos = 0;        // QoS等级
	static unsigned short pkt_id = 0;  // 包ID
	
	unsigned short topic_len = 0; // 主题长度
	unsigned short req_len = 0;   // 请求数据长度
	
	unsigned char type = 0;       // 报文类型
	
	short result = 0;             // 处理结果

	char *dataPtr = NULL;         // 数据指针
	char numBuf[10];              // 数字缓冲区
	int num = 0;                  // 数值变量
	cJSON *raw_json, *params_json, *fan_json;  // JSON对象指针
	type = MQTT_UnPacketRecv(cmd);  // 解析MQTT报文类型
	
	
	switch(type)
	{
		case MQTT_PKT_PUBLISH:  // 收到Publish消息
			
			// 解析Publish报文，提取主题和载荷
			result = MQTT_UnPacketPublish(cmd, &cmdid_topic, &topic_len, &req_payload, &req_len, &qos, &pkt_id);
			if(result == 0)
			{
					raw_json=cJSON_Parse(req_payload);           // 解析JSON数据
					params_json=cJSON_GetObjectItem(raw_json,"params");  // 获取params字段
					fan_json=cJSON_GetObjectItem(params_json,"fan");     // 获取fan字段			
					
					
				if(fan_json != NULL){  // 如果存在风扇控制命令
					
					if(fan_json->valueint == 1)  // 风扇开启命令
					{
						
					}
					else  // 风扇关闭命令
					{
						
					}
				}

				
					cJSON_Delete(raw_json);			     // 释放JSON对象
					MQTT_DeleteBuffer(&mqttPacket);		 // 删包
			}
		
			break;
			
		case MQTT_PKT_PUBACK:	// 发送Publish消息后，平台回复的Ack
			// 无需特殊处理
			break;
		
		default:
			result = -1;
			break;
	}
	
	ESP8266_Clear();	// 清空ESP8266接收缓存
	
	if(result == -1)
		return;
	
	dataPtr = strchr(req_payload, '}');	// 搜索'}'字符位置

	if(dataPtr != NULL && result != -1)	// 如果找到了
	{
		dataPtr++;
		
		// 提取命令控制数据中的数字
		while(*dataPtr >= '0' && *dataPtr <= '9')
		{
			numBuf[num++] = *dataPtr++;
		}
		
		num = atoi((const char *)numBuf);	// 转换为数值形式
	}

	// 释放动态分配的内存
	if(type == MQTT_PKT_CMD || type == MQTT_PKT_PUBLISH)
	{
		MQTT_FreeBuffer(cmdid_topic);
		MQTT_FreeBuffer(req_payload);
	}

}
