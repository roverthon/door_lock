#include "sg90.h"

void TIM_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    TIM_OCInitTypeDef  TIM_OCInitStructure;
    
    //1.使能TIM3时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    //2.使能GPIO端口时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);

    //3.配置GPIO引脚
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9 ;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;         //复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP ;
    GPIO_Init(GPIOC, &GPIO_InitStructure); 

    //4.选择GPIO引脚要使用的复用功能
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource9, GPIO_AF_TIM3);

    //5.配置定时器时钟 20ms
    TIM_TimeBaseStructure.TIM_Prescaler = 84-1;    //TIM3挂载在APB1总线  1000000HZ -- 1us计数1次
    TIM_TimeBaseStructure.TIM_Period    = 20000-1;  //自动重装载值
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;    //分频系数
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //向上计数模式
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);
    
    //6.配置TIM输出比较
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;          //PWM1模式 比较输出模式：CNT<CCR 通道有效，否则通道无效
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;   //使能输出比较功能
    TIM_OCInitStructure.TIM_Pulse       = 500;                      //舵机转到0度 0.5ms -- 500
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;       //高电平有效
    TIM_OC4Init(TIM3, &TIM_OCInitStructure);

    //7.使能通道4预装载寄存器
    TIM_OC4PreloadConfig(TIM3, TIM_OCPreload_Enable);
    
    //8.使能自动重装载预装载寄存器
    TIM_ARRPreloadConfig(TIM3, ENABLE);

    //9.使能定时器
    TIM_Cmd(TIM3, ENABLE);
}
