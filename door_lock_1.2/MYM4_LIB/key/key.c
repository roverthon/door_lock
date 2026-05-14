#include "key.h"
#include "buzzer.h"
#include "delay.h"
#include "iic_oled.h"
#include "iic_oled_bmp.h"
#include "iic_oled_font.h"
#include "hc_sr04.h"
#include <stdio.h>

extern int8_t ss_flag;

/**
  * @brief  初始化矩阵键盘模块
  * @note   GEC-M4开发板矩阵键盘连接
  *         行(输出): PD6, PD7, PC6, PC8
  *         列(输入): PC11, PE5, PA6, PG9
  * @param  None 
  * @retval None
  */
void KEY_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	// 使能GPIO时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);
	
	// 配置行引脚为输出模式 (PD6, PD7, PC6, PC8)
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_8;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	
	// 配置列引脚为输入模式，并启用上拉电阻 (PC11, PE5, PA6, PG9)
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_Init(GPIOG, &GPIO_InitStructure);
}

/**
  * @brief  获取矩阵键盘按键（单次扫描）
  * @note   矩阵键盘布局:
  *         1 2 3 A
  *         4 5 6 B
  *         7 8 9 C
  *         * 0 # D
  * @param  None
  * @retval 返回按键字符，无按键返回 'N'
  */
char KEY_GetMatrixKey(void)
{
	// 扫描第1行
	GPIO_ResetBits(GPIOD, GPIO_Pin_6);
	GPIO_SetBits(GPIOD, GPIO_Pin_7);
	GPIO_SetBits(GPIOC, GPIO_Pin_6);
	GPIO_SetBits(GPIOC, GPIO_Pin_8);
	
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '1'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '2'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '3'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return 'A'; }
	GPIO_SetBits(GPIOD, GPIO_Pin_6);
	
	// 扫描第2行
	GPIO_ResetBits(GPIOD, GPIO_Pin_7);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '4'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '5'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '6'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return 'B'; }
	GPIO_SetBits(GPIOD, GPIO_Pin_7);
	
	// 扫描第3行
	GPIO_ResetBits(GPIOC, GPIO_Pin_6);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '7'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '8'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '9'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return 'C'; }
	GPIO_SetBits(GPIOC, GPIO_Pin_6);
	
	// 扫描第4行
	GPIO_ResetBits(GPIOC, GPIO_Pin_8);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '*'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '0'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '#'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return 'D'; }
	GPIO_SetBits(GPIOC, GPIO_Pin_8);
	
	return 'N';
}

/**
  * @brief  检测按键（带消抖，非阻塞）
  * @param  None
  * @retval 返回按键字符，无按键返回 'N'
  */
char KEY_CheckKey(void)
{
	static uint8_t key_state = 0;  // 0: 空闲状态, 1: 检测到按键, 2: 等待释放
	static char key_pressed = 'N';
	static uint8_t key_count = 0;
	char key_now;
	
	key_now = KEY_GetMatrixKey();
	
	switch(key_state)
	{
		case 0:  // 空闲状态，等待按键按下
			if(key_now != 'N')
			{
				key_pressed = key_now;
				key_count = 1;
				key_state = 1;
			}
			break;
		
		case 1:  // 检测到按键，等待确认（消抖）
			if(key_now == key_pressed)
			{
				key_count++;
				if(key_count >= 3)  // 连续3次检测到相同按键，确认按键有效
				{
					key_state = 2;  // 进入等待释放状态
				}
			}
			else
			{
				key_state = 0;  // 抖动，回到空闲状态
			}
			break;
		
		case 2:  // 等待按键释放
			if(key_now == 'N')
			{
				key_count = 0;
				key_state = 0;  // 按键释放，回到空闲状态
				return key_pressed;  // 返回按键值
			}
			break;
	}
	
	return 'N';
}

/**
  * @brief  密码输入（矩阵键盘版，优化版）
  * @note   使用矩阵键盘输入密码
  *         数字键(0-9): 在当前位置输入数字
  *         '*'键: 移动到下一位
  *         '#'键: 确认并验证密码
  * @param  None 
  * @retval 成功返回0，检测不到人返回-1
  */
int8_t KEY_PassWord_InPut(void)
{
	uint8_t ps_buf[4]   = {1, 1, 1, 1};	// 原始密码
	uint8_t ps_input[4] = {0, 0, 0, 0};	// 用户输入的密码
	
	int8_t ps_i    = 0;					// 当前输入的位置下标
	int8_t ps_flag = 0;					// 密码是否输入完成标志位
	int8_t ps_ret  = 0;					// 判断密码是否正确的返回值
	
	float hc_sr04_dis = 0;				// 超声波距离
	
	char buf[256]  = {0};
	char key_val   = 'N';
	uint8_t dis_count = 0;				// 超声波检测计数器
	
	// 初始化显示
	sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
	OLED_ShowString(10, 4, buf, 16);

	while(1)
	{
		// 超声波检测（每20次循环检测一次，减少干扰）
		dis_count++;
		if(dis_count >= 20)
		{
			dis_count = 0;
			hc_sr04_dis = HC_SR04_GetDis(3.5);
			if(!((hc_sr04_dis > 20) && (hc_sr04_dis < 100)))
			{
				// 检测不到人，清空输入并退出
				ps_i    = 0;
				ps_flag = 0;
				MY_LIB_ClearArray((int8_t *)ps_input, 4);
				sprintf(buf, "                ");
				OLED_ShowString(10, 4, buf, 16);
				BUZZER_WarnVoice(200, 3);
				return -1;
			}
		}

		// 获取按键（非阻塞）
		key_val = KEY_CheckKey();
		if(key_val != 'N')
		{
			BUZZER_TipVoice(100);
			
			// 处理数字键(0-9)
			if(key_val >= '0' && key_val <= '9')
			{
				if(ps_i < 4)
				{
					ps_input[ps_i] = key_val - '0';
					sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
					OLED_ShowString(10, 4, buf, 16);
				}
			}
			// 处理下一位键(*)
			else if(key_val == '*')
			{
				if(ps_i < 4)
				{
					ps_i++;
					if(ps_i == 4)
					{
						ps_flag = 1;
					}
				}
			}
			// 处理确认键(#)
			else if(key_val == '#')
			{
				if(ps_flag == 1)
				{
					ps_ret = MY_LIB_CmpArray(ps_buf, ps_input, 4);
					if(ps_ret == 0)
					{
						ss_flag = 1;
						return 0;
					}
					else
					{
						BUZZER_WarnVoice(1000, 5);
					}
				}
				else
				{
					BUZZER_WarnVoice(200, 10);
				}
				// 恢复初始状态
				ps_i    = 0;
				ps_flag = 0;
				MY_LIB_ClearArray((int8_t *)ps_input, 4);
				sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
				OLED_ShowString(10, 4, buf, 16);
			}
		}
		
		DELAY_MyNms(5);  // 适当延时，降低CPU占用
	}
}
