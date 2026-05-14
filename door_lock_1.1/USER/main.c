/**
  ******************************************************************************
  * @file    main.h
  * @author  rovertyphon
  * @version V0.2.0
  * @date    2025.05.17
  * @brief   说明：
  *
	*				任务1：超声波
	*				任务2：按键密码
	*				任务3：RFID
	*				任务4：开锁(舵机控制)
	*				任务5：巴法云控制
	*				信号量：
	*								ss_keyboard_binary_sem_handle
	* 							ss_rfid_binary_sem_handle;
	*	              ss_opensock_binary_sem_handle;
  *
  ******************************************************************************
  * @attention
  *
  * 本文档只供学习使用，不得商用，违者必究
  *
  * 有疑问或者建议：RoverTyphon@outlook.com
  *
  ******************************************************************************
  */

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#include "hc_sr04.h"
#include "spi_mfrc522.h"
#include "iic_oled.h"
#include "iic_oled_bmp.h"
#include "iic_oled_font.h"
#include "sg90.h"
#include "bafa.h"

// 巴法云控制命令
#define BEMFA_UID      "8b0f48e069f54689b5df5e78e36e2453"
#define WIFI_SSID     "M_25N9"
#define WIFI_PWD      "13727477755"
#define BEMFA_TOPIC   "doorlock"

// 巴法云全局变量
volatile uint8_t wifi_init_flag = 0;
volatile uint8_t bemfa_lock_cmd = 0;
RingBuf_TypeDef wifi_rb;

// 任务控制块指针
static TaskHandle_t app_task1_Handle;
static TaskHandle_t app_task2_Handle;
static TaskHandle_t app_task3_Handle;
static TaskHandle_t app_task4_Handle;
static TaskHandle_t app_task5_Handle;

// 任务函数声明
static void app_task1( void * pvParameters );
static void app_task2( void * pvParameters );
static void app_task3( void * pvParameters );
static void app_task4( void * pvParameters );
static void app_task5( void * pvParameters );

// 信号量
static SemaphoreHandle_t  ss_keyboard_binary_sem_handle;
static SemaphoreHandle_t  ss_rfid_binary_sem_handle;
static SemaphoreHandle_t  ss_opensock_binary_sem_handle;

// 智能门锁全局变量
int8_t ss_flag = 0;
u8  my_card_numberbuf[5] = {102, 47, 178, 1, 250};

// 主函数
int main(void)
{
	BaseType_t xReturned;

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	UART1_Init(115200);

	LED_Init();
	KEY_Init();

	IIC_OLED_Init();
	OLED_Clear();
	OLED_Display_Off();

	TIM_Config();
	SG90(0);

	vSemaphoreCreateBinary(ss_keyboard_binary_sem_handle);
	vSemaphoreCreateBinary(ss_rfid_binary_sem_handle);
	vSemaphoreCreateBinary(ss_opensock_binary_sem_handle);

	xReturned = xTaskCreate(app_task1, "app_task1", 512, NULL, 3, &app_task1_Handle);
	if( xReturned == pdPASS ) printf("app_task1 create success!\r\n");

	xReturned = xTaskCreate(app_task2, "app_task2", 512, NULL, 3, &app_task2_Handle);
	if( xReturned == pdPASS ) printf("app_task2 create success!\r\n");

	xReturned = xTaskCreate(app_task3, "app_task3", 512, NULL, 4, &app_task3_Handle);
	if( xReturned == pdPASS ) printf("app_task3 create success!\r\n");

	xReturned = xTaskCreate(app_task4, "app_task4", 512, NULL, 4, &app_task4_Handle);
	if( xReturned == pdPASS ) printf("app_task4 create success!\r\n");

	xReturned = xTaskCreate(app_task5, "app_task5", 512, NULL, 5, &app_task5_Handle);
	if( xReturned == pdPASS ) printf("app_task5 create success!\r\n");

	vTaskStartScheduler();
}

// UART3配置
static void UART3_Config(uint32_t baud)
{
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

	GPIO_PinAFConfig(GPIOB, GPIO_PinSource10, GPIO_AF_USART3);
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource11, GPIO_AF_USART3);

	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10|GPIO_Pin_11;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	USART_InitStructure.USART_BaudRate    = baud;
	USART_InitStructure.USART_WordLength  = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits    = USART_StopBits_1;
	USART_InitStructure.USART_Parity      = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART3, &USART_InitStructure);

	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
	USART_ClearITPendingBit(USART3, USART_IT_RXNE);
	USART_Cmd(USART3, ENABLE);

	memset(&wifi_rb, 0, sizeof(wifi_rb));
}

uint8_t Wifi_RingBuf_Read(uint8_t *dat)
{
	if(wifi_rb.wr == wifi_rb.rd) return 0;
	*dat = wifi_rb.buf[wifi_rb.rd];
	wifi_rb.rd = (wifi_rb.rd + 1) % BUFFERSIZE;
	return 1;
}

void Wifi_ReadStr(char *buf, uint16_t len)
{
	uint16_t i = 0;
	uint8_t dat;
	memset(buf, 0, len);
	while(Wifi_RingBuf_Read(&dat) && i < len-1)
	{
		buf[i++] = dat;
	}
}

void UART3_SendStr(char *str)
{
	while(*str != '\0')
	{
		while(USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
		USART_SendData(USART3, *str++);
	}
	while(USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET);
}

void UART3_SendData(char *str, int len)
{
	int i;
	for(i = 0; i < len; i++)
	{
		while(USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
		USART_SendData(USART3, *str++);
	}
	while(USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET);
}

bool WIFI_SendAT(char *str, uint16_t time)
{
	char tmpbuf[128] = {0};
	Wifi_ReadStr(tmpbuf, 128);

	UART3_SendStr(str);

	while(time--)
	{
		DELAY_MyNms(1);
		Wifi_ReadStr(tmpbuf, 128);
		if(strstr(tmpbuf, "OK") || strstr(tmpbuf, ">"))
		{
			return true;
		}
	}
	return false;
}

void WIFI_Config(void)
{
	char ap_cmd[64];

	UART3_Config(115200);
	DELAY_MyNms(500);

	UART3_SendStr("+++");
	DELAY_MyNms(1000);

	if (WIFI_SendAT("AT\r\n", 5000))
	{
		printf("WIFI模块正常\r\n");
	}
	else
	{
		printf("WIFI模块异常\r\n");
	}

	if (WIFI_SendAT("AT+CWMODE_DEF=1\r\n", 5000))
	{
		printf("WIFI模式设置成功\r\n");
	}

	sprintf(ap_cmd, "AT+CWJAP_DEF=\"%s\",\"%s\"\r\n", WIFI_SSID, WIFI_PWD);
	if (WIFI_SendAT(ap_cmd, 10000))
	{
		printf("WIFI连接路由器成功\r\n");
	}

	WIFI_SendAT("AT+CIPMODE=1\r\n", 5000);
	if(WIFI_SendAT("AT+CIPSTART=\"TCP\",\"bemfa.com\",8344\r\n", 10000))
	{
		printf("连接巴法云服务器成功\r\n");
	}
	WIFI_SendAT("AT+CIPSEND\r\n", 5000);

	wifi_init_flag = 1;
}

bool Bemfa_Subscribe(char *topic, uint16_t time)
{
	char buf[256] = {0};
	char tmp[128] = {0};

	Wifi_ReadStr(tmp, 128);
	sprintf(buf, "cmd=1&uid=%s&topic=%s\r\n", BEMFA_UID, topic);
	UART3_SendData(buf, strlen(buf));

	while(time--)
	{
		DELAY_MyNms(1);
		Wifi_ReadStr(tmp, 128);
		if(strstr(tmp, "cmd=1&res=1"))
		{
			return true;
		}
	}
	return false;
}

void Bemfa_ParseMsg(void)
{
	char recv[256] = {0};
	Wifi_ReadStr(recv, 256);

	if(strstr(recv, "msg=on"))
	{
		printf("收到指令：开锁\r\n");
		bemfa_lock_cmd = 1;
		xSemaphoreGive(ss_opensock_binary_sem_handle);
	}
	else if(strstr(recv, "msg=off"))
	{
		printf("收到指令：关锁\r\n");
		bemfa_lock_cmd = 0;
		SG90(0);
	}
}

// USART3中断
void USART3_IRQHandler(void)
{
	uint8_t data;
	uint16_t nextWr;

	if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)
	{
		data = USART_ReceiveData(USART3);
		nextWr = (wifi_rb.wr + 1) % BUFFERSIZE;
		if(nextWr != wifi_rb.rd)
		{
			wifi_rb.buf[wifi_rb.wr] = data;
			wifi_rb.wr = nextWr;
		}
		if(wifi_init_flag)
		{
			while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
			USART_SendData(USART1, data);
		}
	}
}

// 任务1：超声波
static void app_task1( void * pvParameters )
{
	float hc_sr04_dis = 0;
	HC_SR04_Init();
	DELAY_MyNms(2000);

	for( ;; )
	{
		hc_sr04_dis = HC_SR04_GetDis(3.5);
		if((hc_sr04_dis>20) && (hc_sr04_dis<4000))
		{
			printf("hc_sr04_dis == %0.2fmm\r\n", hc_sr04_dis);
			if( hc_sr04_dis < 100)
			{
				xSemaphoreGive(ss_keyboard_binary_sem_handle);
				xSemaphoreGive(ss_rfid_binary_sem_handle);
				printf("已触发开锁机制\r\n");
				vTaskDelay(2000);
			}
		}
		vTaskDelay(500);
	}
}

// 获取中文字符居中位置
int8_t GetChirCenter(uint8_t ch_num)
{
	if(ch_num>7) return -1;
	return 64 - (ch_num*18)/2;
}

// 任务2：按键密码
static void app_task2( void * pvParameters )
{
	int8_t ch_len = 0;

	for( ;; )
	{
		xSemaphoreTake(ss_keyboard_binary_sem_handle, portMAX_DELAY);

		OLED_Display_On();
		OLED_Clear();

		OLED_DrawBMP(0, 6, 128, 8, xiahuaxian_BMP);

		ch_len = GetChirCenter(5);
		OLED_ShowCHinese(ch_len+0,    0, 0);
		OLED_ShowCHinese(ch_len+18,   0, 1);
		OLED_ShowCHinese(ch_len+18*2, 0, 2);
		OLED_ShowCHinese(ch_len+18*3, 0, 3);
		OLED_ShowCHinese(ch_len+18*4, 0, 4);

		KEY_PassWord_InPut();

		if(ss_flag == 1)
		{
			xSemaphoreGive(ss_opensock_binary_sem_handle);
			ss_flag = 0;
		}

		OLED_Clear();
		OLED_Display_Off();

		vTaskDelay(1);
	}
}

// 任务3：RFID
static void app_task3( void * pvParameters )
{
	for( ;; )
	{
		xSemaphoreTake(ss_rfid_binary_sem_handle, portMAX_DELAY);

		MFRC522_Initializtion();
		SPI_MFRC522Test();

		if(ss_flag == 1)
		{
			xSemaphoreGive(ss_opensock_binary_sem_handle);
			ss_flag = 0;
		}

		vTaskDelay(500);
	}
}

// 任务4：开锁(舵机控制)
static void app_task4( void * pvParameters )
{
	for( ;; )
	{
		xSemaphoreTake(ss_opensock_binary_sem_handle, portMAX_DELAY);

		SG90(90);
		LED_WaterRunning(500, ORDER);

		vTaskDelay(5000);

		if(bemfa_lock_cmd == 0)
		{
			SG90(0);
		}

		vTaskDelay(500);
	}
}

// 发送巴法云心跳包
void Bemfa_Heartbeat(void)
{
	char buf[256] = {0};
	sprintf(buf, "cmd=0&uid=%s&topic=%s\r\n", BEMFA_UID, BEMFA_TOPIC);
	UART3_SendData(buf, strlen(buf));
}

// 任务5：巴法云控制
static void app_task5( void * pvParameters )
{
	uint32_t heartbeat_count = 0;

	WIFI_Config();
	DELAY_MyNms(1000);

	if(Bemfa_Subscribe(BEMFA_TOPIC, 5000))
	{
		printf("订阅主题成功\r\n");
	}

	for( ;; )
	{
		Bemfa_ParseMsg();
		
		// 心跳包：每30秒发送一次(150 * 200ms = 30秒)
		heartbeat_count++;
		if(heartbeat_count >= 150)
		{
			Bemfa_Heartbeat();
			heartbeat_count = 0;
			printf("发送心跳包\r\n");
		}
		
		vTaskDelay(200);
	}
}
