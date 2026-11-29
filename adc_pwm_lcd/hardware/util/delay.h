#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

void Dri_Delay_Init(void);   /* 初始化 SysTick（其实可不调，硬件默认） */
void Dri_Delay_us(uint32_t us);
void Dri_Delay_ms(uint32_t ms);

#endif
