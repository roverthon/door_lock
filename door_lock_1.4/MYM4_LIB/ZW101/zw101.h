#ifndef __ZW101_H__
#define __ZW101_H__

#include <stdint.h>      // 必须添加！提供 uint8_t, uint16_t, int32_t 等类型
#include "stm32f4xx.h"   // 添加 STM32 外设定义

// FreeRTOS 相关（如果需要）
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define FPM_LED_OFF		0
#define FPM_LED_RED		1
#define FPM_LED_GREEN	2
#define FPM_LED_BLUE	3

// 声明外部变量（使用 uart.c 中的变量）
extern QueueHandle_t g_queue_fpm;
extern volatile uint8_t u2_recvbuf[];   // 改为 uart.c 中的变量名
extern volatile uint8_t u2_count;       // 改为 uart.c 中的变量名
extern volatile uint8_t u2_flag;        // 改为 uart.c 中的变量名

// 函数声明
extern void fpm_init(void);
extern void fpm_send_data(int length, uint8_t buffer[]);
extern void fpm_sleep(void);
extern int32_t fpm_empty(void);
extern int32_t fpm_id_total(uint16_t *total);
extern uint8_t fpm_ctrl_led(uint8_t color);
extern const char *fpm_error_code_auto_enroll(uint8_t error_code);
extern int32_t fpm_idenify_auto(uint16_t *id);
/* 自动认证指纹 - 带状态返回的版本 */
extern int32_t fpm_idenify_auto_ex(uint16_t *id, uint8_t *status);

extern int32_t fpm_enroll_auto(uint16_t id);
/* 删除指定ID的指纹 */
extern int32_t fpm_delete_id(uint16_t id);
/* 检测是否有手指按压 */
extern int32_t fpm_detect_finger(uint8_t *has_finger);

extern int32_t fpm_detect_finger_simple(uint8_t *has_finger);
#endif