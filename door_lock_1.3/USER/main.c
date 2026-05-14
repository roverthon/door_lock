/**
  ******************************************************************************
  * @file    main.h
  * @author  rovertyphon
  * @version V0.2.0
  * @date    2025.06.07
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
#include "bemfa.h"

// 中文GBK编码字符串定义
#define GBK_YICHUFA      "\xD2\xD1\xB4\xA5\xB7\xA2\xBF\xAA\xCB\xF8\xBB\xFA\xD6\xC6"  // 已触发开锁机制
#define GBK_DINGYUE_OK   "\xB6\xA9\xD4\xC4\xD6\xF7\xCC\xE2\xB3\xC9\xB9\xA6"          // 订阅主题成功
#define GBK_XIN_TIAO     "\xB7\xA2\xCB\xCD\xD0\xC4\xCC\xF8\xB0\xFC"                  // 发送心跳包

// 智能门锁全局变量
int8_t ss_flag = 0;
u8  my_card_numberbuf[5] = {102, 47, 178, 1, 250};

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

	xReturned = xTaskCreate(app_task1, "app_task1", 512, NULL, 2, &app_task1_Handle);
	if( xReturned == pdPASS ) printf("app_task1 create success!\r\n");

	xReturned = xTaskCreate(app_task2, "app_task2", 512, NULL, 2, &app_task2_Handle);
	if( xReturned == pdPASS ) printf("app_task2 create success!\r\n");

	xReturned = xTaskCreate(app_task3, "app_task3", 512, NULL, 3, &app_task3_Handle);
	if( xReturned == pdPASS ) printf("app_task3 create success!\r\n");

	xReturned = xTaskCreate(app_task4, "app_task4", 512, NULL, 3, &app_task4_Handle);
	if( xReturned == pdPASS ) printf("app_task4 create success!\r\n");

	xReturned = xTaskCreate(app_task5, "app_task5", 512, NULL, 4, &app_task5_Handle);
	if( xReturned == pdPASS ) printf("app_task5 create success!\r\n");

	vTaskStartScheduler();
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
		if((hc_sr04_dis>0) && (hc_sr04_dis<4000))
		{
			printf("hc_sr04_dis == %0.2fmm\r\n", hc_sr04_dis);
			if( hc_sr04_dis < 100)
			{
				xSemaphoreGive(ss_keyboard_binary_sem_handle);
				xSemaphoreGive(ss_rfid_binary_sem_handle);
				printf("%s\r\n", GBK_YICHUFA);
				vTaskDelay(1000);
			}
		}
		vTaskDelay(1000);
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

		// 本地开锁控制：舵机转到90度，保持5秒后自动关锁
		SG90(90);
		LED_WaterRunning(500, ORDER);

		// 5秒后检查巴法云状态，如果没有设置为开锁，则自动关锁
		vTaskDelay(5000);
		if(bemfa_lock_cmd == 0)
		{
			SG90(0);
		}

		vTaskDelay(500);
	}
}

// 任务5：巴法云控制
static void app_task5( void * pvParameters )
{
	uint32_t heartbeat_count = 0;

	Bemfa_Init();
	DELAY_MyNms(1000);

	if(Bemfa_Subscribe(BEMFA_TOPIC))
	{
		printf("%s\r\n", GBK_DINGYUE_OK);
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
			printf("%s\r\n", GBK_XIN_TIAO);
		}

		vTaskDelay(200);
	}
}
