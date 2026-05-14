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
  * @brief  ��ʼ��key����ģ��
  * @note   GEC-M4������
  *				S1(˿ӡ��)->KEY0(������)->PA0(оƬ����)
  *				S2(˿ӡ��)->KEY1(������)->PE2(оƬ����)
  *				S3(˿ӡ��)->KEY2(������)->PE3(оƬ����)
  *				S4(˿ӡ��)->KEY3(������)->PE4(оƬ����)
  * @param  None 
  * @retval None
  */
void KEY_Init(void)
{
	// 0��GPIOƬ��������Ϣ��ʼ���ṹ��
	GPIO_InitTypeDef GPIO_InitStructure;
	
	// 1��ʹ��GPIOƬ�������Ӳ��ʱ��					
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	// 2������GPIOƬ�����������						
	GPIO_InitStructure.GPIO_Pin			= GPIO_Pin_0;					// ���ţ���0������
	GPIO_InitStructure.GPIO_Mode		= GPIO_Mode_IN;					// ģʽ������ģʽ
	// GPIO_InitStructure.GPIO_Speed  	= GPIO_High_Speed;				// �ٶȣ�����(100MHz)
	GPIO_InitStructure.GPIO_PuPd		= GPIO_PuPd_NOPULL;				// ��������������
	// GPIO_InitStructure.GPIO_OType   	= GPIO_OType_PP;				// ������ͣ��������
	GPIO_Init(GPIOA, &GPIO_InitStructure);								// ʹ�øú����������õ���Ϣд�뵽��Ӧ�ļĴ�����
	
	GPIO_InitStructure.GPIO_Pin		= GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4;	// ���ţ���2��3��4������
	GPIO_Init(GPIOE, &GPIO_InitStructure);								// ʹ�øú����������õ���Ϣд�뵽��Ӧ�ļĴ�����
}




/**
  * @brief  ��������
  * @note   GEC-M4�������ϵİ�����������ʵ��
  *         (key1���������ּ�1�� key2���������ּ�1)
  *         (key3������ȷ������һλ�� key4������ȷ������)
  * @param  None 
  * @retval None
  */
int8_t KEY_PassWord_InPut(void)
{
	uint8_t ps_buf[4]   = {1, 1, 1, 1};	// ԭʼ����(�洢��SRAM)(����ѧϰӲ���뵽ROM(FLASH)�п��Ը���ȫ�Ĵ洢�ڴ˴�)(����ѧϰWIFIģ�飬��ͨ�������ƶ��·�����)
	uint8_t ps_input[4] = {0, 0, 0, 0};	// �û����������
	
	int8_t ps_num  = 0;					// ��ǰ����
	int8_t ps_i    = 0;					// ��ǰ�����λ���±�
	int8_t ps_flag = 0;					// �����Ƿ�������ɱ�־λ
	int8_t ps_ret  = 0;					// �ж������Ƿ���ȷ�ķ���ֵ
	
	float hc_sr04_dis = 0;				// ����������
	
	char buf[256]  = {0};

	while(1)
	{
		// ������ⳬ������ֻ�м�⵽����(����<100mm)���ܼ�����������
		hc_sr04_dis = HC_SR04_GetDis(3.5);
		if(!((hc_sr04_dis>20) && (hc_sr04_dis<100)))
		{
			// ��ⲻ���ˣ�������벢�˳����ȴ��´γ���������
			ps_num  = 0;
			ps_i    = 0;
			ps_flag = 0;
			MY_LIB_ClearArray((int8_t *)ps_input, 4);
			sprintf(buf, "                ");
			OLED_ShowString(10,4, buf,16);
			BUZZER_WarnVoice(200, 3);
			return -1;
		}

		// ��ʾ����
		sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
		OLED_ShowString(10,4, buf,16);  

		// 2������1�����ּ�1
		if(KEY1 == 0)			// �жϰ����Ƿ���
		{
			// ��������ʾ��
			BUZZER_TipVoice(100);			
			// ���ּ�1
			ps_num++;
			if(ps_num > 9)
				ps_num = 0;
			// ��ֵ
			ps_input[ps_i] = ps_num;
			// ���Ӱ�������ʱ�䣬����ֻ����һ��(����ʱ���������������)
			DELAY_MyNms(20);	
			while(KEY1 == 0);	
			DELAY_MyNms(20);		
		}
		
		// 3������2�����ּ�1
		if(KEY2 == 0)			
		{
			// ��������ʾ��
			BUZZER_TipVoice(100);
			// ���ּ�1
			ps_num--;
			if(ps_num < 0)
				ps_num = 9;
			// ��ֵ
			ps_input[ps_i] = ps_num;
			// ���Ӱ�������ʱ�䣬����ֻ����һ��(����ʱ���������������)
			DELAY_MyNms(20);	
			while(KEY2 == 0);	
			DELAY_MyNms(20);		
		}
		
		// 4������3��ȷ������һλ
		if(KEY3 == 0)			
		{
			// ��������ʾ��
			BUZZER_TipVoice(100);
			// ����ǰλ�õ�ֵȷ�����룬������һλ
			ps_input[ps_i] = ps_num;		
			ps_num 		   = 0;			// ���¿�ʼ����
			ps_i++;						// ��ǰ�����λ���±�+1
			if(ps_i == 4)				// ps_i����4˵����λ�����������
			{
				ps_flag = 1;			// ����������ɱ�־λ
			}
			// ���Ӱ�������ʱ�䣬����ֻ����һ��(����ʱ���������������)
			DELAY_MyNms(20);	
			while(KEY3== 0);	
			DELAY_MyNms(20);		
		}
		
		// 5������4��ȷ�ϲ���֤
		if(KEY4 == 0)			
		{
			// ��������ʾ��
			BUZZER_TipVoice(100);
			// ����ȷ���ж�
			if(ps_flag == 1)	// ����������ɲ�ȷ��
			{
				ps_ret = MY_LIB_CmpArray(ps_buf, ps_input, 4);
				if(ps_ret == 0)	// �ɹ������ñ�־λ������������⵽������
				{
					ss_flag = 1;
					return 0;
				}
				else			// ʧ�ܣ�����5��ľ����������ʾ����
				{
					BUZZER_WarnVoice(1000, 5);
				}
			}	
			else				// ����û���������	
			{
				BUZZER_WarnVoice(200, 10);
			}
			// �ָ�����ʼ״̬���ȴ��´�����
			ps_num  = 0;
			ps_i    = 0;
			ps_flag = 0;
			MY_LIB_ClearArray((int8_t *)ps_input, 4);
			// ���Ӱ�������ʱ�䣬����ֻ����һ��(����ʱ���������������)
			DELAY_MyNms(20);	
			while(KEY4== 0);	
			DELAY_MyNms(20);		
		}
	}
}




