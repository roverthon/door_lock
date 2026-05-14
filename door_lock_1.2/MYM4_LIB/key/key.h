/**
  ******************************************************************************
  * @file    key.h
  * @author  FZetc
  * @version V0.0.1
  * @date    2025.12.26
  * @brief   1.初始化矩阵键盘模块
  *          2.获取矩阵键盘按键
  *          3.密码输入功能
  ******************************************************************************
  * @attention
  *
  * 此文件仅供学习使用，请勿用于商业用途
  *
  ******************************************************************************
  */

#ifndef __KEY_H	
#define __KEY_H

// 一些标准头文件
#include "stm32f4xx.h" 
#include "my_config.h"
#include "my_lib.h"
#include "my_reg.h"

// 矩阵键盘引脚定义
// 行(输出): PD6, PD7, PC6, PC8
// 列(输入): PC11, PE5, PA6, PG9

// 函数声明
extern void   KEY_Init(void);
extern char   KEY_GetMatrixKey(void);
extern int8_t KEY_PassWord_InPut(void);

#endif /* __KEY_H */
