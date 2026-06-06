#include "zw101.h"
#include "stdint.h"
#include "stm32f4xx.h"
#include "stm32f4xx_tim.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_usart.h"
#include "uart.h"  // 添加，使用 uart.c 中的变量

// FreeRTOS 相关
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

// 定义缺失的宏（如果 FreeRTOSConfig.h 中没有定义）
#ifndef configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#endif

// 定义全局变量
QueueHandle_t g_queue_fpm = NULL;

// 调试打印函数（如果没有定义）
#ifndef dgb_printf_safe
#define dgb_printf_safe printf
#endif

static NVIC_InitTypeDef   NVIC_InitStructure;
static TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;


//模块LED灯控制协议
static const uint8_t fpm_led_blue[16]  = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x07,0x3C,0x03,0x01,0x01,0x00,0x00,0x49};
static const uint8_t fpm_led_red[16]   = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x07,0x3C,0x02,0x04,0x04,0x02,0x00,0x50};
static const uint8_t fpm_led_green[16] = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x07,0x3C,0x02,0x02,0x02,0x02,0x00,0x4C};
static const uint8_t fpm_led_off[16]   = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x07,0x3C,0x03,0x00,0x00,0x00,0x00,0x47};

static void tim4_init(void)
{
    // 使能tim4的硬件时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    
    // 配置tim4的分频值、计数值
    TIM_TimeBaseStructure.TIM_Period = 10 - 1;  // 1ms
    TIM_TimeBaseStructure.TIM_Prescaler = 8400 - 1;
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
    
    // 配置tim4的中断
    TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE);
    
    NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    TIM_Cmd(TIM4, ENABLE);
}

static uint16_t check_sum(uint8_t *buf, uint32_t len)
{
    uint16_t sum = 0;
    uint8_t *p = buf;
    
    while(len--)
        sum += *p++;
    
    return sum;
}

/**
 * @brief   USART2串口发送函数
 * @param   length: 发送数组长度
 * @param   buffer[]: 需要发送的功能协议数组
 * @return  None
 */
void fpm_send_data(int32_t length, uint8_t buffer[])
{
    int32_t i;
    
    for(i = 0; i < length; i++)
    {
        USART_SendData(USART2, buffer[i]);
        while(!USART_GetFlagStatus(USART2, USART_FLAG_TXE));
    }
    
    // 使用 uart.c 中的变量
    u2_flag = 0;    // 重置标志
    u2_count = 0;   // 重置计数
}

/**
 * @brief   发送睡眠指令
 */
void fpm_sleep(void)
{
    uint8_t buf_tx[12] = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x03,0x33,0x00,0x37};
    fpm_send_data(12, buf_tx);
}

uint8_t fpm_ctrl_led(uint8_t color)
{
    if(color == FPM_LED_RED)
        fpm_send_data(16, (uint8_t *)fpm_led_red);
    if(color == FPM_LED_GREEN)
        fpm_send_data(16, (uint8_t *)fpm_led_green);
    if(color == FPM_LED_BLUE)
        fpm_send_data(16, (uint8_t *)fpm_led_blue);
    if(color == FPM_LED_OFF)
        fpm_send_data(16, (uint8_t *)fpm_led_off);
    return 0;
}

/* 清空指纹 */
int32_t fpm_empty(void)
{
    uint32_t timeout = 4000;
    BaseType_t xReturn = pdFALSE;
    uint8_t buf_tx[12] = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x03,0x0D,0x00,0x11};
    uint8_t buf_rx[64] = {0};
    
    fpm_send_data(12, buf_tx);
    
    xQueueReset(g_queue_fpm);
    
    xReturn = xQueueReceive(g_queue_fpm, buf_rx, timeout);
    if(xReturn != pdPASS)
    {
        dgb_printf_safe("[fpm_empty] xQueueReceive error code is %d\r\n", xReturn);
        return -1;
    }
    
    if(buf_rx[0] != 0xEF && buf_rx[1] != 0x01)
    {
        dgb_printf_safe("[fpm_empty] 请检查硬件连接\r\n");
        return -1;
    }
    
    if(buf_rx[9] != 0x00)
    {
        dgb_printf_safe("[fpm_empty] 清空指纹：失败 %02X\r\n", buf_rx[9]);
        dgb_printf_safe("[fpm_empty] 请不要按压指纹模块\r\n");
        return -1;
    }
    return 0;
}

/* 删除指定ID的指纹 */
int32_t fpm_delete_id(uint16_t id)
{
    uint32_t timeout = 4000;
    BaseType_t xReturn = pdFALSE;
    uint8_t buf_tx[14];
    uint8_t buf_rx[64] = {0};
    uint16_t cs = 0;
    
    buf_tx[0] = 0xEF; buf_tx[1] = 0x01;
    buf_tx[2] = 0xFF; buf_tx[3] = 0xFF; buf_tx[4] = 0xFF; buf_tx[5] = 0xFF;
    buf_tx[6] = 0x01;
    buf_tx[7] = 0x00; buf_tx[8] = 0x07;
    buf_tx[9] = 0x0C;
    buf_tx[10] = (id >> 8) & 0xFF;
    buf_tx[11] = id & 0xFF;
    buf_tx[12] = 0x01;
    
    cs = check_sum(&buf_tx[6], 7);
    buf_tx[13] = cs & 0xFF;
    
    fpm_send_data(14, buf_tx);
    
    xQueueReset(g_queue_fpm);
    
    xReturn = xQueueReceive(g_queue_fpm, buf_rx, timeout);
    if(xReturn != pdPASS)
    {
        dgb_printf_safe("[fpm_delete_id] xQueueReceive error code is %d\r\n", xReturn);
        return -1;
    }
    
    if(buf_rx[0] != 0xEF && buf_rx[1] != 0x01)
    {
        dgb_printf_safe("[fpm_delete_id] 请检查硬件连接\r\n");
        return -1;
    }
    
    if(buf_rx[9] != 0x00)
    {
        dgb_printf_safe("[fpm_delete_id] 删除指纹 ID:%d 失败，错误码: %02X\r\n", id, buf_rx[9]);
        if(buf_rx[9] == 0x0C)
            dgb_printf_safe("[fpm_delete_id] 指纹ID不存在\r\n");
        return -1;
    }
    
    return 0;
}

/* 自动注册指纹 */
int32_t fpm_enroll_auto(uint16_t id)
{
    uint8_t buf_tx[17];
    uint8_t buf_rx[64] = {0};
    uint16_t cs = 0;
    uint32_t timeout = 4000;
    BaseType_t xReturn = pdFALSE;
    
    buf_tx[0] = 0xEF; buf_tx[1] = 0x01;
    buf_tx[2] = 0xFF; buf_tx[3] = 0xFF; buf_tx[4] = 0xFF; buf_tx[5] = 0xFF;
    buf_tx[6] = 0x01;
    buf_tx[7] = 0x00; buf_tx[8] = 0x08;
    buf_tx[9] = 0x31;
    buf_tx[10] = (id >> 8) & 0xFF; buf_tx[11] = id & 0xFF;
    buf_tx[12] = 2;
    buf_tx[13] = 0x00;
    buf_tx[14] = 0x3F;
    
    cs = check_sum(&buf_tx[6], 9);
    buf_tx[15] = (cs >> 8) & 0xFF;
    buf_tx[16] = cs & 0xFF;
    
    fpm_send_data(17, buf_tx);
    
    xQueueReset(g_queue_fpm);
    
    xReturn = xQueueReceive(g_queue_fpm, buf_rx, timeout);
    if(xReturn != pdPASS)
    {
        dgb_printf_safe("[fpm_enroll_auto] xQueueReceive error code is %d\r\n", xReturn);
        return -1;
    }
    
    if(buf_rx[0] != 0xEF && buf_rx[1] != 0x01)
    {
        dgb_printf_safe("[fpm_enroll_auto] 自动注册指纹:数据包异常！\r\n");
        dgb_printf_safe("[fpm_enroll_auto] 1.检查硬件连接\r\n");
        dgb_printf_safe("[fpm_enroll_auto] 2.检查是否有按压指纹模块\r\n");
        return -1;
    }
    
    if(buf_rx[9] != 0x00)
    {
        dgb_printf_safe("[fpm_enroll_auto] 自动注册指纹：失败 %02X\r\n", buf_rx[9]);
        return -1;
    }
    
    return 0;
}

/* 自动认证指纹 */
int32_t fpm_idenify_auto(uint16_t *id)
{
    uint8_t buf_tx[17];
    uint8_t buf_rx[64] = {0};
    uint16_t cs = 0;
    uint32_t timeout = 4000;
    BaseType_t xReturn = pdFALSE;
    
    buf_tx[0] = 0xEF; buf_tx[1] = 0x01;
    buf_tx[2] = 0xFF; buf_tx[3] = 0xFF; buf_tx[4] = 0xFF; buf_tx[5] = 0xFF;
    buf_tx[6] = 0x01;
    buf_tx[7] = 0x00; buf_tx[8] = 0x08;
    buf_tx[9] = 0x32;
    buf_tx[10] = 80;
    buf_tx[11] = (*id >> 8) & 0xFF; buf_tx[12] = *id & 0xFF;
    buf_tx[13] = 0x00;
    buf_tx[14] = 0x07;
    
    cs = check_sum(&buf_tx[6], 9);
    buf_tx[15] = (cs >> 8) & 0xFF;
    buf_tx[16] = cs & 0xFF;
    
    fpm_send_data(17, buf_tx);
    
    xQueueReset(g_queue_fpm);
    
    xReturn = xQueueReceive(g_queue_fpm, buf_rx, timeout);
    if(xReturn != pdPASS)
    {
        dgb_printf_safe("[fpm_idenify_auto] xQueueReceive error code is %d\r\n", xReturn);
        return -1;
    }
    
    if(buf_rx[0] != 0xEF && buf_rx[1] != 0x01)
    {
        dgb_printf_safe("[fpm_idenify_auto] 自动验证指纹:数据包异常！\r\n");
        dgb_printf_safe("[fpm_idenify_auto] 1.检查硬件连接\r\n");
        dgb_printf_safe("[fpm_idenify_auto] 2.检查是否有按压指纹模块\r\n");
        return -1;
    }
    
    if(buf_rx[9] != 0x00)
    {
        dgb_printf_safe("[fpm_idenify_auto] 自动验证指纹：失败 %02X\r\n", buf_rx[9]);
        return -1;
    }
    
    if(((buf_rx[13] << 8) | buf_rx[14]) == 0xFFFF)
    {
        dgb_printf_safe("[fpm_idenify_auto] 自动验证指纹：分数值异常，可能没有存在该指纹\r\n");
        return -1;
    }
    
    *id = (buf_rx[11] << 8) | buf_rx[12];
    
    return 0;
}

// 添加一个简单的手指检测函数，超时短，不打印错误
int32_t fpm_detect_finger_simple(uint8_t *has_finger)
{
    uint8_t buf_tx[12] = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x03,0x24,0x00,0x28};
    uint8_t buf_rx[64] = {0};
    
    xQueueReset(g_queue_fpm);
    fpm_send_data(12, buf_tx);
    
    // 使用100ms短超时
    BaseType_t xReturn = xQueueReceive(g_queue_fpm, buf_rx, pdMS_TO_TICKS(100));
    
    if(xReturn != pdPASS)
    {
        *has_finger = 0;
        return -1;
    }
    
    if(buf_rx[0] == 0xEF && buf_rx[1] == 0x01)
    {
        if(buf_rx[9] == 0x00)
        {
            *has_finger = 1;  // 有手指
            return 0;
        }
        else if(buf_rx[9] == 0x21)
        {
            *has_finger = 0;  // 无手指
            return 0;
        }
    }
    
    *has_finger = 0;
    return -1;
}

/* 自动认证指纹 - 带状态返回的版本 */
int32_t fpm_idenify_auto_ex(uint16_t *id, uint8_t *status)
{
    uint8_t buf_tx[17];
    uint8_t buf_rx[64] = {0};
    uint16_t cs = 0;
    uint32_t timeout = 4000;
    BaseType_t xReturn = pdFALSE;
    
    buf_tx[0] = 0xEF; buf_tx[1] = 0x01;
    buf_tx[2] = 0xFF; buf_tx[3] = 0xFF; buf_tx[4] = 0xFF; buf_tx[5] = 0xFF;
    buf_tx[6] = 0x01;
    buf_tx[7] = 0x00; buf_tx[8] = 0x08;
    buf_tx[9] = 0x32;
    buf_tx[10] = 80;
    buf_tx[11] = (*id >> 8) & 0xFF; buf_tx[12] = *id & 0xFF;
    buf_tx[13] = 0x00;
    buf_tx[14] = 0x07;
    
    cs = check_sum(&buf_tx[6], 9);
    buf_tx[15] = (cs >> 8) & 0xFF;
    buf_tx[16] = cs & 0xFF;
    
    fpm_send_data(17, buf_tx);
    
    xQueueReset(g_queue_fpm);
    
    xReturn = xQueueReceive(g_queue_fpm, buf_rx, timeout);
    if(xReturn != pdPASS)
    {
        dgb_printf_safe("[fpm_idenify_auto] xQueueReceive error code is %d\r\n", xReturn);
        *status = 0xFF; // 通信超时
        return -1;
    }
    
    if(buf_rx[0] != 0xEF && buf_rx[1] != 0x01)
    {
        dgb_printf_safe("[fpm_idenify_auto] 自动验证指纹:数据包异常！\r\n");
        *status = 0xFE; // 数据异常
        return -1;
    }
    
    // 根据确认码判断状态
    switch(buf_rx[9])
    {
        case 0x00:  // 成功
            if(((buf_rx[13] << 8) | buf_rx[14]) == 0xFFFF)
            {
                *status = 0x02; // 分数异常
                return -1;
            }
            *id = (buf_rx[11] << 8) | buf_rx[12];
            *status = 0x00; // 验证成功
            return 0;
            
        case 0x21:  // 无手指
            *status = 0x01; // 等待手指
            return -1;
            
        case 0x29:  // 指纹不匹配
            *status = 0x02; // 验证失败
            return -1;
            
        default:    // 其他错误
            *status = 0x03; // 其他错误
            dgb_printf_safe("[fpm_idenify_auto] 自动验证指纹：失败 %02X\r\n", buf_rx[9]);
            return -1;
    }
}

/* 检测是否有手指按压 */
int32_t fpm_detect_finger(uint8_t *has_finger)
{
    uint8_t buf_tx[12] = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x03,0x24,0x00,0x28};
    uint8_t buf_rx[64] = {0};
    uint32_t timeout = 1000;
    BaseType_t xReturn = pdFALSE;
    
    fpm_send_data(12, buf_tx);
    
    xQueueReset(g_queue_fpm);
    xReturn = xQueueReceive(g_queue_fpm, buf_rx, timeout);
    
    if(xReturn != pdPASS)
    {
        return -1;
    }
    
    if(buf_rx[9] == 0x00)
    {
        *has_finger = 1;  // 有手指
    }
    else if(buf_rx[9] == 0x21)
    {
        *has_finger = 0;  // 无手指
    }
    else
    {
        return -1;
    }
    
    return 0;
}


/* 获取有效指纹总数 */
int32_t fpm_id_total(uint16_t *total)
{
    uint32_t timeout = 4000;
    BaseType_t xReturn = pdFALSE;
    uint8_t buf_tx[12] = {0xEF,0x01,0xFF,0xFF,0xFF,0xFF,0x01,0x00,0x03,0x1D,0x00,0x21};
    uint8_t buf_rx[64] = {0};
    
    fpm_send_data(12, buf_tx);
    
    xQueueReset(g_queue_fpm);
    
    xReturn = xQueueReceive(g_queue_fpm, buf_rx, timeout);
    if(xReturn != pdPASS)
    {
        dgb_printf_safe("[fpm_id_total] xQueueReceive error code is %d\r\n", xReturn);
        return -1;
    }
    
    if(buf_rx[0] != 0xEF && buf_rx[1] != 0x01)
    {
        dgb_printf_safe("[fpm_id_total] 请检查硬件连接\r\n");
        return -1;
    }
    
    if(buf_rx[9] != 0x00)
    {
        dgb_printf_safe("[fpm_id_total] 获取有效指纹总数：失败 %02X\r\n", buf_rx[9]);
        dgb_printf_safe("[fpm_id_total] 请不要按压指纹模块\r\n");
        return -1;
    }
    
    *total = (buf_rx[10] << 8) | buf_rx[11];
    
    return 0;
}

/**
 * @brief   初始化FPM383C指纹模块
 */
void fpm_init(void)
{
    tim4_init();
    UART2_Init(57600);  // 使用你已有的 UART2_Init 函数
    fpm_sleep();
}

const char *fpm_error_code_auto_enroll(uint8_t error_code)
{
    const char *p;
    
    switch(error_code)
    {
        case 0x00: p = "自动注册成功"; break;
        case 0x01: p = "自动执行失败"; break;
        case 0x07: p = "生成特征失败"; break;
        case 0x0A: p = "合并模板"; break;
        case 0x0B: p = "ID号超出范围"; break;
        case 0x1F: p = "指纹库已满"; break;
        case 0x22: p = "指纹模板非空"; break;
        case 0x25: p = "录入次数设置错误"; break;
        case 0x26: p = "超时"; break;
        case 0x27: p = "指纹已存在"; break;
        case 0x31: p = "功能与加密等级不匹配"; break;
        default: p = "模块返回确认码有误"; break;
    }
    
    return p;
}

// TIM4 中断处理函数（会覆盖 timer.c 中的，如果冲突可删除此函数）
void TIM4_IRQHandler(void)
{
    static uint32_t cnt = 0;
    uint32_t ulReturn;
    
    ulReturn = taskENTER_CRITICAL_FROM_ISR();
    
    if(TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)
    {
        // 注意：u2_count 是 uint8_t，需要类型转换
        if(cnt != (uint32_t)u2_count)
        {
            cnt = (uint32_t)u2_count;
        }
        else if(cnt && (cnt == (uint32_t)u2_count))
        {
            if(g_queue_fpm != NULL)
            {
                xQueueSendFromISR(g_queue_fpm, (void *)&u2_recvbuf, NULL);
            }
            memset((void *)u2_recvbuf, 0, sizeof(u2_recvbuf));
            u2_count = 0;
            cnt = 0;
        }
        TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
    }
    
    taskEXIT_CRITICAL_FROM_ISR(ulReturn);
}

