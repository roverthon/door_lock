/**
  ******************************************************************************
  * @file    bemfa.c
  * @author  RoverTyphon
  * @version V0.0.1
  * @date    2026.05.07
  * @brief   巴法云TCP通信控制实现
  ******************************************************************************
  * @attention
  *
  * 		本文档只供学习使用，不得商用，违者必究
  *
  *     有疑问或者建议：RoverTyphon@outlook.com 
	*
  ******************************************************************************
  */
 
#include "bemfa.h"
#include "uart.h"
#include "delay.h"
#include "sg90.h"
#include <stdio.h>
#include <string.h>

// 中文GBK编码字符串定义
#define GBK_WIFI_OK       "\xCE\xDE\xB7\xC0\xC4\xA3\xBF\xE9\xD5\xFD\xB3\xA3"              // WIFI模块正常
#define GBK_WIFI_ERR      "\xCE\xDE\xB7\xC0\xC4\xA3\xBF\xE9\xD2\xEC\xB3\xA3"              // WIFI模块异常
#define GBK_WIFI_MODE     "\xCE\xDE\xB7\xC0\xC4\xA3\xCA\xBD\xC9\xE8\xC9\xE7\xB9\xA6"      // WIFI模式设置成功
#define GBK_WIFI_AP       "\xCE\xDE\xB7\xC0\xC4\xA3\xC1\xAC\xBD\xD3\xC2\xB7\xC6\xC4\xBE\xB3\xC9\xB9\xA6"  // WIFI连接路由器成功
#define GBK_SERVER_OK     "\xAC\xB1\xBD\xD3\xB0\xCD\xB7\xA8\xD4\xCB\xCE\xF7\xC6\xF7\xB3\xC9\xB9\xA6"      // 连接巴法云服务器成功
#define GBK_DINGYUE_CMD   "\xB7\xA2\xCB\xCD\xB6\xA9\xD4\xC4\xD6\xF7\xCC\xE2"              // 发送订阅指令
#define GBK_DINGYUE_OK    "\xB6\xA9\xD4\xC4\xB3\xC9\xB9\xA6"                              // 订阅成功
#define GBK_DINGYUE_ERR   "\xB6\xA9\xD4\xC4\xCA\xA7\xB0\xDC\xB7\xFE\xCE\xF7\xC6\xF7\xB8\xB4\xD4\xA4ERROR"  // 订阅失败，服务器返回ERROR
#define GBK_RETRY         "\xD6\xD8\xCA\xBF\xB6\xA9\xD4\xC4\xB7\xFE\xCA\xFD\xB4\xCE\xCA\xBF\xD6\xB5"  // 重试订阅，剩余次数
#define GBK_RETRY_END     "\xB6\xA9\xD4\xC4\xCA\xA7\xB0\xDC\xB7\xFE\xCA\xFD\xB4\xCE\xCA\xBF\xD6\xB5\xD2\xD1\xD3\xC3\xCD\xEA"  // 订阅失败，重试次数已用完
#define GBK_RECONNECT     "\xD2\xC2\xCA\xBF\xD6\xD8\xD0\xC2\xC1\xAC\xBD\xD3\xB0\xCD\xB7\xA8\xD4\xCB..."  // 尝试重新连接巴法云...
#define GBK_RECONNECT_OK  "\xD8\xD4\xD0\xC2\xC1\xAC\xBD\xD3\xB0\xCD\xB7\xA8\xD4\xCB\xCE\xF7\xC6\xF7\xB3\xC9\xB9\xA6"  // 重新连接巴法云服务器成功
#define GBK_RECONNECT_ERR "\xD8\xD4\xD0\xC2\xC1\xAC\xBD\xD3\xB0\xCD\xB7\xA8\xD4\xCB\xCE\xF7\xC6\xF7\xCA\xA7\xB0\xDC"  // 重新连接巴法云服务器失败
#define GBK_CMD_OPEN      "\xCA\xDC\xB5\xBD\xD6\xB8\xC1\xEE\xFF\x1A\xBF\xAA\xCB\xF8"                              // 收到指令：开锁
#define GBK_CMD_CLOSE     "\xCA\xDC\xB5\xBD\xD6\xB8\xC1\xEE\xFF\x1A\xB9\xD8\xCB\xF8"                             // 收到指令：关锁
#define GBK_RECV_ERR      "\xCA\xDC\xB5\xBD\xCE\xF7\xC6\xF7\xCE\xF3\xCE\xD2\xCF\xEE\xD3\xC9\xB7\xFE\xCE\xF7\xB8\xB4\xD4\xA4\xB7\xFE\xCE\xF7\xC1\xAC\xBD\xD3..."  // 收到服务器错误响应，尝试重新连接...

// 巴法云控制命令
volatile uint8_t wifi_init_flag = 0;
volatile uint8_t bemfa_lock_cmd = 0;

// 环形缓冲区相关
#define BUFFERSIZE 256
typedef struct {
    uint8_t buf[BUFFERSIZE];
    uint16_t wr;
    uint16_t rd;
} RingBuf_TypeDef;

static RingBuf_TypeDef wifi_rb;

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
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10 | GPIO_Pin_11;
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

// 串口3发送字符串
static void UART3_SendStr(char *str)
{
    while(*str != '\0')
    {
        while(USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
        USART_SendData(USART3, *str++);
    }
    while(USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET);
}

// 串口3发送数据
static void UART3_SendData(char *str, int len)
{
    int i;
    for(i = 0; i < len; i++)
    {
        while(USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
        USART_SendData(USART3, *str++);
    }
    while(USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET);
}

// 环形缓冲区读取
static uint8_t Wifi_RingBuf_Read(uint8_t *dat)
{
    if(wifi_rb.wr == wifi_rb.rd) return 0;
    *dat = wifi_rb.buf[wifi_rb.rd];
    wifi_rb.rd = (wifi_rb.rd + 1) % BUFFERSIZE;
    return 1;
}

// 读取字符串
static void Wifi_ReadStr(char *buf, uint16_t len)
{
    uint16_t i = 0;
    uint8_t dat;
    memset(buf, 0, len);
    while(Wifi_RingBuf_Read(&dat) && i < len-1)
    {
        buf[i++] = dat;
    }
}

// 发送AT指令并等待响应
static bool WIFI_SendAT(char *str, uint16_t time)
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

// 重新连接巴法云
static bool Bemfa_Reconnect(void)
{
    printf("%s\r\n", GBK_RECONNECT);

    WIFI_SendAT("AT+CIPCLOSE\r\n", 3000);
    DELAY_MyNms(1000);

    WIFI_SendAT("AT+CIPMODE=1\r\n", 3000);
    if(WIFI_SendAT("AT+CIPSTART=\"TCP\",\"bemfa.com\",8344\r\n", 10000))
    {
        printf("%s\r\n", GBK_RECONNECT_OK);
        WIFI_SendAT("AT+CIPSEND\r\n", 3000);
        return true;
    }

    printf("%s\r\n", GBK_RECONNECT_ERR);
    return false;
}

// 巴法云初始化
void Bemfa_Init(void)
{
    char ap_cmd[64];

    UART3_Config(115200);
    DELAY_MyNms(500);

    UART3_SendStr("+++");
    DELAY_MyNms(1000);

    if (WIFI_SendAT("AT\r\n", 5000))
    {
        printf("%s\r\n", GBK_WIFI_OK);
    }
    else
    {
        printf("%s\r\n", GBK_WIFI_ERR);
        return;
    }

    if (WIFI_SendAT("AT+CWMODE_DEF=1\r\n", 5000))
    {
        printf("%s\r\n", GBK_WIFI_MODE);
    }

    sprintf(ap_cmd, "AT+CWJAP_DEF=\"%s\",\"%s\"\r\n", WIFI_SSID, WIFI_PWD);
    if (WIFI_SendAT(ap_cmd, 10000))
    {
        printf("%s\r\n", GBK_WIFI_AP);
    }

    WIFI_SendAT("AT+CIPMODE=1\r\n", 5000);
    if(WIFI_SendAT("AT+CIPSTART=\"TCP\",\"bemfa.com\",8344\r\n", 10000))
    {
        printf("%s\r\n", GBK_SERVER_OK);
    }
    WIFI_SendAT("AT+CIPSEND\r\n", 5000);

    wifi_init_flag = 1;
}

// 连接巴法云TCP服务器
bool Bemfa_Connect(void)
{
    WIFI_SendAT("AT+CIPMODE=1\r\n", 5000);
    if(WIFI_SendAT("AT+CIPSTART=\"TCP\",\"bemfa.com\",8344\r\n", 10000))
    {
        printf("%s\r\n", GBK_SERVER_OK);
        return true;
    }
    return false;
}

// 订阅主题
bool Bemfa_Subscribe(const char *topic)
{
    char buf[256] = {0};
    char tmp[128] = {0};
    uint32_t timeout;
    uint8_t retry_count = 3;

retry:
    Wifi_ReadStr(tmp, 128);
    sprintf(buf, "cmd=1&uid=%s&topic=%s\r\n", BEMFA_UID, topic);
    UART3_SendData(buf, strlen(buf));
    printf("%s: %s", GBK_DINGYUE_CMD, buf);

    timeout = 5000;
    while(timeout--)
    {
        DELAY_MyNms(1);
        Wifi_ReadStr(tmp, 128);
        if(strstr(tmp, "cmd=1&res=1"))
        {
            printf("%s\r\n", GBK_DINGYUE_OK);
            return true;
        }
        else if(strstr(tmp, "ERROR"))
        {
            printf("%s\r\n", GBK_DINGYUE_ERR);
            break;
        }
    }

    retry_count--;
    if(retry_count > 0)
    {
        printf("%s: %d\r\n", GBK_RETRY, retry_count);
        DELAY_MyNms(2000);
        Bemfa_Reconnect();
        goto retry;
    }

    printf("%s\r\n", GBK_RETRY_END);
    return false;
}

// 发布消息
bool Bemfa_Publish(const char *topic, const char *msg)
{
    char buf[256] = {0};

    sprintf(buf, "cmd=2&uid=%s&topic=%s&msg=%s\r\n", BEMFA_UID, topic, msg);
    UART3_SendData(buf, strlen(buf));

    return true;
}

// 发送心跳包
void Bemfa_Heartbeat(void)
{
    char buf[256] = {0};
    sprintf(buf, "cmd=0&uid=%s&topic=%s\r\n", BEMFA_UID, BEMFA_TOPIC);
    UART3_SendData(buf, strlen(buf));
}

// 解析消息
void Bemfa_ParseMsg(void)
{
    char recv[256] = {0};
    Wifi_ReadStr(recv, 256);

    if(strstr(recv, "msg=on"))
    {
        printf("%s\r\n", GBK_CMD_OPEN);
        bemfa_lock_cmd = 1;
        SG90(90);  // 收到开锁指令，舵机转到90度
    }
    else if(strstr(recv, "msg=off"))
    {
        printf("%s\r\n", GBK_CMD_CLOSE);
        bemfa_lock_cmd = 0;
        SG90(0);   // 收到关锁指令，舵机转到0度
    }
    else if(strstr(recv, "ERROR"))
    {
        printf("%s\r\n", GBK_RECV_ERR);
        Bemfa_Reconnect();
        Bemfa_Subscribe(BEMFA_TOPIC);
    }
}

// USART3中断处理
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
