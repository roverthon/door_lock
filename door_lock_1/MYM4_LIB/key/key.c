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
  * @brief  初始化key按键模块
  * @note   GEC-M4开发板
  *				S1(丝印层)->KEY0(网络标号)->PA0(芯片引脚)
  *				S2(丝印层)->KEY1(网络标号)->PE2(芯片引脚)
  *				S3(丝印层)->KEY2(网络标号)->PE3(芯片引脚)
  *				S4(丝印层)->KEY3(网络标号)->PE4(芯片引脚)
  * @param  None 
  * @retval None
  */
void KEY_Init(void)
{
	// 0、GPIO片内外设信息初始化结构体
	GPIO_InitTypeDef GPIO_InitStructure;
	
	// 1、使能GPIO片内外设的硬件时钟					
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	// 2、配置GPIO片内外设的引脚						
	GPIO_InitStructure.GPIO_Pin			= GPIO_Pin_0;					// 引脚：第0根引脚
	GPIO_InitStructure.GPIO_Mode		= GPIO_Mode_IN;					// 模式：输入模式
	// GPIO_InitStructure.GPIO_Speed  	= GPIO_High_Speed;				// 速度：高速(100MHz)
	GPIO_InitStructure.GPIO_PuPd		= GPIO_PuPd_NOPULL;				// 上下拉：不设置
	// GPIO_InitStructure.GPIO_OType   	= GPIO_OType_PP;				// 输出类型：推挽输出
	GPIO_Init(GPIOA, &GPIO_InitStructure);								// 使用该函数，将配置的信息写入到相应的寄存器中
	
	GPIO_InitStructure.GPIO_Pin		= GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4;	// 引脚：第2、3、4根引脚
	GPIO_Init(GPIOE, &GPIO_InitStructure);								// 使用该函数，将配置的信息写入到相应的寄存器中
}




/**
  * @brief  密码输入
  * @note   GEC-M4开发板上的按键密码输入实现
  *         (key1按键：数字加1， key2按键：数字减1)
  *         (key3按键：确认输入一位， key4按键：确认输入)
  * @param  None 
  * @retval None
  */
int8_t KEY_PassWord_InPut(void)
{
	uint8_t ps_buf[4]   = {1, 1, 1, 1};	// 原始密码(存储在SRAM)(后续学习硬编码到ROM(FLASH)中可以更安全的存储在此处)(后续学习WIFI模块，可通过网络云端下发密码)
	uint8_t ps_input[4] = {0, 0, 0, 0};	// 用户输入的密码
	
	int8_t ps_num  = 0;					// 当前数字
	int8_t ps_i    = 0;					// 当前输入的位置下标
	int8_t ps_flag = 0;					// 密码是否输入完成标志位
	int8_t ps_ret  = 0;					// 判断密码是否正确的返回值
	
	float hc_sr04_dis = 0;				// 超声波距离
	
	char buf[256]  = {0};

	while(1)
	{
		// 持续检测超声波，只有检测到有人(距离<100mm)才能继续输入密码
		hc_sr04_dis = HC_SR04_GetDis(3.5);
		if(!((hc_sr04_dis>20) && (hc_sr04_dis<100)))
		{
			// 检测不到人，清空输入并退出，等待下次超声波触发
			ps_num  = 0;
			ps_i    = 0;
			ps_flag = 0;
			MY_LIB_ClearArray((int8_t *)ps_input, 4);
			sprintf(buf, "                ");
			OLED_ShowString(10,4, buf,16);
			BUZZER_WarnVoice(200, 3);
			return -1;
		}

		// 显示密码
		sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
		OLED_ShowString(10,4, buf,16);  

		// 2、按键1：数字加1
		if(KEY1 == 0)			// 判断按键是否按下
		{
			// 蜂鸣器提示音
			BUZZER_TipVoice(100);			
			// 数字加1
			ps_num++;
			if(ps_num > 9)
				ps_num = 0;
			// 赋值
			ps_input[ps_i] = ps_num;
			// 添加按键消抖时间，按键只触发一次(按键时间过长会连续触发)
			DELAY_MyNms(20);	
			while(KEY1 == 0);	
			DELAY_MyNms(20);		
		}
		
		// 3、按键2：数字减1
		if(KEY2 == 0)			
		{
			// 蜂鸣器提示音
			BUZZER_TipVoice(100);
			// 数字减1
			ps_num--;
			if(ps_num < 0)
				ps_num = 9;
			// 赋值
			ps_input[ps_i] = ps_num;
			// 添加按键消抖时间，按键只触发一次(按键时间过长会连续触发)
			DELAY_MyNms(20);	
			while(KEY2 == 0);	
			DELAY_MyNms(20);		
		}
		
		// 4、按键3：确认输入一位
		if(KEY3 == 0)			
		{
			// 蜂鸣器提示音
			BUZZER_TipVoice(100);
			// 将当前位置的值确认输入，进入下一位
			ps_input[ps_i] = ps_num;		
			ps_num 		   = 0;			// 重新开始计数
			ps_i++;						// 当前输入的位置下标+1
			if(ps_i == 4)				// ps_i等于4说明四位密码输入完成
			{
				ps_flag = 1;			// 设置输入完成标志位
			}
			// 添加按键消抖时间，按键只触发一次(按键时间过长会连续触发)
			DELAY_MyNms(20);	
			while(KEY3== 0);	
			DELAY_MyNms(20);		
		}
		
		// 5、按键4：确认并验证
		if(KEY4 == 0)			
		{
			// 蜂鸣器提示音
			BUZZER_TipVoice(100);
			// 密码确认判断
			if(ps_flag == 1)	// 密码输入完成才确认
			{
				ps_ret = MY_LIB_CmpArray(ps_buf, ps_input, 4);
				if(ps_ret == 0)	// 成功则设置标志位，开锁任务会检测到并开锁
				{
					ss_flag = 1;
					return 0;
				}
				else			// 失败，则响5秒的警告蜂鸣声提示错误
				{
					BUZZER_WarnVoice(1000, 5);
				}
			}	
			else				// 密码没有输入完成	
			{
				BUZZER_WarnVoice(200, 10);
			}
			// 恢复到初始状态，等待下次输入
			ps_num  = 0;
			ps_i    = 0;
			ps_flag = 0;
			MY_LIB_ClearArray((int8_t *)ps_input, 4);
			// 添加按键消抖时间，按键只触发一次(按键时间过长会连续触发)
			DELAY_MyNms(20);	
			while(KEY4== 0);	
			DELAY_MyNms(20);		
		}
	}
}




