#include "sg90.h"

void TIM_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    TIM_OCInitTypeDef  TIM_OCInitStructure;
    
    //1.开启TIM9的时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM9, ENABLE);

    //2.开启GPIO端口时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);

    //3.配置GPIO引脚
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5 ;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;         //复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP ;
    GPIO_Init(GPIOE, &GPIO_InitStructure); 

    //4.选择GPIO引脚要复用的功能 
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource5, GPIO_AF_TIM9);

    //5.配置定时器的时基 20ms
    TIM_TimeBaseStructure.TIM_Prescaler = 168-1;    //TIM9挂载在APB2总线  1000000HZ -- 1us计数1次
    TIM_TimeBaseStructure.TIM_Period    = 20000-1;  //自动重载值
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;    //不分频
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //递增计数
    TIM_TimeBaseInit(TIM9, &TIM_TimeBaseStructure);
    
    //6.配置TIM的输出比较
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;          //PWM1模式 递增计数模式下 CNT<CCR 通道有效,否则通道无效
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;   //开启输出比较功能
    TIM_OCInitStructure.TIM_Pulse       = 500;                      //舵机转动0度 0.5ms -- 500
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;       //高电平有效
    TIM_OC1Init(TIM9, &TIM_OCInitStructure);

    //7.TIMx_CCMRx 寄存器中的 OCxPE 位置 1 使能相应预装载寄存器
    TIM_OC1PreloadConfig(TIM9, TIM_OCPreload_Enable);
    
    //8.将 TIMx_CR1 寄存器中的 ARPE 位置 1 使能自动重载预装载寄存器
    TIM_ARRPreloadConfig(TIM9, ENABLE);

    //9.开启定时器
    TIM_Cmd(TIM9, ENABLE);
}
