#ifndef __BAFA_H
#define __BAFA_H

#include "stm32f4xx.h"
#include <stdbool.h>

#define BEMFA_UID      "8b0f48e069f54689b5df5e78e36e2453"
#define WIFI_SSID     "M_25N9"
#define WIFI_PWD      "13727477755"
#define BEMFA_TOPIC   "doorlock"

#define BUFFERSIZE  512

typedef struct
{
    uint8_t buf[BUFFERSIZE];
    uint16_t wr;
    uint16_t rd;
}RingBuf_TypeDef;

extern volatile uint8_t wifi_init_flag;
extern volatile uint8_t bemfa_lock_cmd;
extern RingBuf_TypeDef wifi_rb;

void UART3_SendStr(char *str);
void UART3_SendData(char *str, int len);
bool Bemfa_Subscribe(char *topic, uint16_t time);
void Bemfa_ParseMsg(void);

#endif
