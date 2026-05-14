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
  * @brief  ��ʼ���������ģ��
  * @note   GEC-M4����������������
  *         ��(���): PD6, PD7, PC6, PC8
  *         ��(����): PC11, PE5, PA6, PG9
  * @param  None 
  * @retval None
  */
void KEY_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	// ʹ��GPIOʱ��
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);
	
	// ����������Ϊ���ģʽ (PD6, PD7, PC6, PC8)
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_8;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	
	// ����������Ϊ����ģʽ���������������� (PC11, PE5, PA6, PG9)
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
  * @brief  ��ȡ������̰���������ɨ�裩
  * @note   ������̲���:
  *         1 2 3 A
  *         4 5 6 B
  *         7 8 9 C
  *         * 0 # D
  * @param  None
  * @retval ���ذ����ַ����ް������� 'N'
  */
char KEY_GetMatrixKey(void)
{
	// ɨ���1��
	GPIO_ResetBits(GPIOD, GPIO_Pin_6);
	GPIO_SetBits(GPIOD, GPIO_Pin_7);
	GPIO_SetBits(GPIOC, GPIO_Pin_6);
	GPIO_SetBits(GPIOC, GPIO_Pin_8);
	
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '1'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '2'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return '3'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_6); return 'A'; }
	GPIO_SetBits(GPIOD, GPIO_Pin_6);
	
	// ɨ���2��
	GPIO_ResetBits(GPIOD, GPIO_Pin_7);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '4'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '5'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return '6'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOD, GPIO_Pin_7); return 'B'; }
	GPIO_SetBits(GPIOD, GPIO_Pin_7);
	
	// ɨ���3��
	GPIO_ResetBits(GPIOC, GPIO_Pin_6);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '7'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '8'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return '9'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_6); return 'C'; }
	GPIO_SetBits(GPIOC, GPIO_Pin_6);
	
	// ɨ���4��
	GPIO_ResetBits(GPIOC, GPIO_Pin_8);
	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '*'; }
	if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '0'; }
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return '#'; }
	if(GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9) == 0) { GPIO_SetBits(GPIOC, GPIO_Pin_8); return 'D'; }
	GPIO_SetBits(GPIOC, GPIO_Pin_8);
	
	return 'N';
}

/**
  * @brief  ��ⰴ��������������������
  * @param  None
  * @retval ���ذ����ַ����ް������� 'N'
  */
char KEY_CheckKey(void)
{
	static uint8_t key_state = 0;  // 0: ����״̬, 1: ��⵽����, 2: �ȴ��ͷ�
	static char key_pressed = 'N';
	static uint8_t key_count = 0;
	char key_now;
	
	key_now = KEY_GetMatrixKey();
	
	switch(key_state)
	{
		case 0:  // ����״̬���ȴ���������
			if(key_now != 'N')
			{
				key_pressed = key_now;
				key_count = 1;
				key_state = 1;
			}
			break;
		
		case 1:  // ��⵽�������ȴ�ȷ�ϣ�������
			if(key_now == key_pressed)
			{
				key_count++;
				if(key_count >= 3)  // ����3�μ�⵽��ͬ������ȷ�ϰ�����Ч
				{
					key_state = 2;  // ����ȴ��ͷ�״̬
				}
			}
			else
			{
				key_state = 0;  // �������ص�����״̬
			}
			break;
		
		case 2:  // �ȴ������ͷ�
			if(key_now == 'N')
			{
				key_count = 0;
				key_state = 0;  // �����ͷţ��ص�����״̬
				return key_pressed;  // ���ذ���ֵ
			}
			break;
	}
	
	return 'N';
}

/**
  * @brief  �������루������̰棬�Ż��棩
  * @note   ʹ�þ��������������
  *         ���ּ�(0-9): �ڵ�ǰλ����������
  *         '*'��: �ƶ�����һλ
  *         '#'��: ȷ�ϲ���֤����
  * @param  None 
  * @retval �ɹ�����0����ⲻ���˷���-1
  */
int8_t KEY_PassWord_InPut(void)
{
	uint8_t ps_buf[4]   = {1, 1, 1, 1};	// ԭʼ����
	uint8_t ps_input[4] = {0, 0, 0, 0};	// �û����������
	
	int8_t ps_i    = 0;					// ��ǰ�����λ���±�
	int8_t ps_flag = 0;					// �����Ƿ�������ɱ�־λ
	int8_t ps_ret  = 0;					// �ж������Ƿ���ȷ�ķ���ֵ
	
	float hc_sr04_dis = 0;				// ����������
	
	char buf[256]  = {0};
	char key_val   = 'N';
	uint8_t dis_count = 0;				// ��������������
	
	// ��ʼ����ʾ
	sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
	OLED_ShowString(10, 4, buf, 16);

	while(1)
	{
		// ��������⣨ÿ20��ѭ�����һ�Σ����ٸ��ţ�
		dis_count++;
		if(dis_count >= 20)
		{
			dis_count = 0;
			hc_sr04_dis = HC_SR04_GetDis(3.5);
			if(!((hc_sr04_dis > 20) && (hc_sr04_dis < 100)))
			{
				// ��ⲻ���ˣ�������벢�˳�
				ps_i    = 0;
				ps_flag = 0;
				MY_LIB_ClearArray((int8_t *)ps_input, 4);
				sprintf(buf, "                ");
				OLED_ShowString(10, 4, buf, 16);
				BUZZER_WarnVoice(200, 3);
				return -1;
			}
		}

		// ��ȡ��������������
		key_val = KEY_CheckKey();
		if(key_val != 'N')
		{
			BUZZER_TipVoice(100);
			
			// �������ּ�(0-9)
			if(key_val >= '0' && key_val <= '9')
			{
				if(ps_i < 4)
				{
					ps_input[ps_i] = key_val - '0';
					sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
					OLED_ShowString(10, 4, buf, 16);
				}
			}
			// ������һλ��(*)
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
			// ����ȷ�ϼ�(#)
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
				// �ָ���ʼ״̬
				ps_i    = 0;
				ps_flag = 0;
				MY_LIB_ClearArray((int8_t *)ps_input, 4);
				sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
				OLED_ShowString(10, 4, buf, 16);
			}
		}
		
		DELAY_MyNms(5);  // �ʵ���ʱ������CPUռ��
	}
}
