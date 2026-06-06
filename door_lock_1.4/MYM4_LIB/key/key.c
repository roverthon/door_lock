#include "key.h"
#include "buzzer.h"
#include "delay.h"
#include "iic_oled.h"
#include "iic_oled_bmp.h"
#include "iic_oled_font.h"
#include "hc_sr04.h"
#include <stdio.h>

// 外部声明全局变量：用于标记密码验证成功的标志位
extern int8_t ss_flag;

/**
  * @brief  初始化矩阵键盘相关GPIO引脚
  * @note   GEC-M4开发板矩阵键盘引脚定义
  *         行(输出): PD6, PD7, PC6, PC8
  *         列(输入): PC11, PE5, PA6, PG9
  * @param  None
  * @retval None
  */
void KEY_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;  // 定义GPIO初始化结构体
	
	// 使能矩阵键盘所有用到的GPIO端口时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);
	
	// 配置矩阵键盘行引脚为推挽输出模式 (PD6, PD7, PC6, PC8)
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;      // 输出模式
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      // 推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;    // 高速模式
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;   // 无上下拉
	
	// 初始化PD6、PD7引脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	
	// 初始化PC6、PC8引脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_8;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	
	// 配置矩阵键盘列引脚为上拉输入模式 (PC11, PE5, PA6, PG9)
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;       // 输入模式
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;       // 上拉输入
	
	// 初始化PC11引脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	
	// 初始化PE5引脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	// 初始化PA6引脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	// 初始化PG9引脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_Init(GPIOG, &GPIO_InitStructure);
}

/**
  * @brief  获取矩阵键盘按键值（扫描方式）
  * @note   矩阵键盘按键布局:
  *         1 2 3 A
  *         4 5 6 B
  *         7 8 9 C
  *         * 0 # D
  * @param  None
  * @retval 返回按键字符，无按键返回 'N'
  */
char KEY_GetMatrixKey(void)
{
	// 扫描第1行：拉低PD6，其余行拉高
	GPIO_ResetBits(GPIOD, GPIO_Pin_6);
	GPIO_SetBits(GPIOD, GPIO_Pin_7);
	GPIO_SetBits(GPIOC, GPIO_Pin_6);
	GPIO_SetBits(GPIOC, GPIO_Pin_8);
	
	// 判断第1行各列按键是否按下
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '1'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '2'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '3'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return 'A'; }
	GPIO_SetBits(GPIOD, GPIO_Pin_6);  // 复位PD6
	
	// 扫描第2行：拉低PD7，其余行拉高
	GPIO_ResetBits(GPIOD, GPIO_Pin_7);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '4'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '5'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '6'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return 'B'; }
	GPIO_SetBits(GPIOD, GPIO_Pin_7);  // 复位PD7
	
	// 扫描第3行：拉低PC6，其余行拉高
	GPIO_ResetBits(GPIOC, GPIO_Pin_6);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '7'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '8'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '9'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return 'C'; }
	GPIO_SetBits(GPIOC, GPIO_Pin_6);  // 复位PC6
	
	// 扫描第4行：拉低PC8，其余行拉高
	GPIO_ResetBits(GPIOC, GPIO_Pin_8);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '*'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '0'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '#'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return 'D'; }
	GPIO_SetBits(GPIOC, GPIO_Pin_8);  // 复位PC8
	
	return 'N';  // 无按键按下
}

/**
  * @brief  检测按键（消抖处理，防止按键抖动误触发）
  * @param  None
  * @retval 返回有效按键字符，无有效按键返回 'N'
  */
char KEY_CheckKey(void)
{
	static uint8_t key_state = 0;  // 按键状态机：0-空闲状态，1-检测到按键，2-等待松开
	static char key_pressed = 'N'; // 记录按下的按键值
	static uint8_t key_count = 0;  // 按键稳定计数
	char key_now;                  // 当前按键值
	
	key_now = KEY_GetMatrixKey();  // 获取当前按键
	
	switch(key_state)
	{
		case 0:  // 空闲状态：等待按键按下
			if(key_now != 'N')
			{
				key_pressed = key_now;   // 记录按键值
				key_count = 1;           // 计数初始化
				key_state = 1;           // 切换到按键确认状态
			}
			break;
		
		case 1:  // 检测到按键：等待稳定确认（消抖）
			if(key_now == key_pressed)
			{
				key_count++;
				if(key_count >= 3)  // 连续3次检测到相同按键，判定为有效按键
				{
					key_state = 2;  // 切换到等待松开状态
				}
			}
			else
			{
				key_state = 0;  // 按键抖动，回到空闲状态
			}
			break;
		
		case 2:  // 等待按键松开
			if(key_now == 'N')
			{
				key_count = 0;
				key_state = 0;        // 按键松开，回到空闲状态
				return key_pressed;   // 返回有效按键值
			}
			break;
	}
	
	return 'N';  // 无有效按键
}

/**
  * @brief  密码输入函数（矩阵键盘+蜂鸣器+OLED+超声波）
  * @note   按键功能定义：
  *         数字键(0-9)：输入密码数字
  *         '*'键：切换密码输入位
  *         '#'键：密码确认校验
  * @param  None
  * @retval 成功返回0，检测离开返回-1
  */
int8_t KEY_PassWord_InPut(void)
{
	uint8_t ps_buf[4]   = {1, 1, 1, 1};	// 预设正确密码
	uint8_t ps_input[4] = {0, 0, 0, 0};	// 用户输入的密码缓存
	
	int8_t ps_i    = 0;					// 当前密码输入位下标
	int8_t ps_flag = 0;					// 密码4位输入完成标志
	int8_t ps_ret  = 0;					// 密码对比结果
	
	float hc_sr04_dis = 0;				// 超声波检测距离
	
	char buf[256]  = {0};               // OLED显示缓存
	char key_val   = 'N';               // 按键值
	uint8_t dis_count = 0;				// 超声波检测计数
	
	// OLED初始化显示：4个0
	sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
	OLED_ShowString(10, 4, buf, 16);

	while(1)
	{
		// 超声波检测：每循环20次检测一次距离，判断用户是否离开
		dis_count++;
		if(dis_count >= 20)
		{
			dis_count = 0;
			hc_sr04_dis = HC_SR04_GetDis(3.5);
			// 距离不在20~100cm范围内，判定用户离开
			if(!((hc_sr04_dis > 20) && (hc_sr04_dis < 100)))
			{
				// 复位密码输入状态
				ps_i    = 0;
				ps_flag = 0;
				MY_LIB_ClearArray((int8_t *)ps_input, 4);  // 清空输入缓存
				sprintf(buf, "                ");
				OLED_ShowString(10, 4, buf, 16);
				BUZZER_WarnVoice(200, 3);  // 蜂鸣器提示
				return -1;                // 返回离开标志
			}
		}

		// 获取按键值
		key_val = KEY_CheckKey();
		if(key_val != 'N')
		{
			BUZZER_TipVoice(100);  // 按键按下提示音
			
			// 数字键0-9：输入密码
			if(key_val >= '0' && key_val <= '9')
			{
				if(ps_i < 4)
				{
					ps_input[ps_i] = key_val - '0';  // 字符转数字
					// OLED刷新显示输入的密码
					sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
					OLED_ShowString(10, 4, buf, 16);
				}
			}
			// *键：切换下一个输入位
			else if(key_val == '*')
			{
				if(ps_i < 4)
				{
					ps_i++;
					if(ps_i == 4)
					{
						ps_flag = 1;  // 4位密码输入完成
					}
				}
			}
			// #键：确认密码并校验
			else if(key_val == '#')
			{
				if(ps_flag == 1)  // 已输入4位密码
				{
					// 对比预设密码和输入密码
					ps_ret = MY_LIB_CmpArray(ps_buf, ps_input, 4);
					if(ps_ret == 0)  // 密码正确
					{
						ss_flag = 1;  // 置位成功标志
						return 0;     // 返回成功
					}
					else  // 密码错误
					{
						BUZZER_WarnVoice(1000, 5);  // 错误报警
					}
				}
				else  // 未输满4位就确认
				{
					BUZZER_WarnVoice(200, 10);  // 提示错误
				}
				// 校验完成，复位所有状态
				ps_i    = 0;
				ps_flag = 0;
				MY_LIB_ClearArray((int8_t *)ps_input, 4);
				sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
				OLED_ShowString(10, 4, buf, 16);
			}
		}
		
		DELAY_MyNms(5);  // 短延时，降低CPU占用
	}
}