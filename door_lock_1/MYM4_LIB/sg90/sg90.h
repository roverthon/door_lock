#ifndef __SG90_H
#define __SG90_H

#include "stm32f4xx.h"

#define SG90(X) TIM_SetCompare1(TIM9,X*2000/180+500)

extern void TIM_Config(void);






#endif
