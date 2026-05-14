/**
  ******************************************************************************
  * @file    bemfa.h
  * @author  FZetc
  * @version V0.0.1
  * @date    2026.05.07
  * @brief   巴法云TCP通信控制
  ******************************************************************************
  * @attention
  *
  * 此文件仅供学习使用，请勿用于商业用途
  *
  ******************************************************************************
  */

#ifndef __BEMFA_H
#define __BEMFA_H

#include "stm32f4xx.h"
#include <stdbool.h>

// 巴法云配置宏定义
#define BEMFA_UID      "8b0f48e069f54689b5df5e78e36e2453"
#define BEMFA_TOPIC    "lock002"
#define BEMFA_SERVER   "bemfa.com"
#define BEMFA_PORT     8344

// WiFi配置宏定义
#define WIFI_SSID      "M_25N9"
#define WIFI_PWD       "13727477755"

// 全局变量声明
extern volatile uint8_t wifi_init_flag;
extern volatile uint8_t bemfa_lock_cmd;

// 函数声明
extern void Bemfa_Init(void);
extern bool Bemfa_Connect(void);
extern bool Bemfa_Subscribe(const char *topic);
extern bool Bemfa_Publish(const char *topic, const char *msg);
extern void Bemfa_Heartbeat(void);
extern void Bemfa_ParseMsg(void);

#endif /* __BEMFA_H */
