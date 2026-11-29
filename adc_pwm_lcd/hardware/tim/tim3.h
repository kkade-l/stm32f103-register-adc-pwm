#ifndef __TIM3_H
#define __TIM3_H

#include "stm32f10x.h"

void Dri_TIM3_PWM_Init(void);        /* TIM3_CH1(PA6) PWM，PSC=71, ARR=999 → 1kHz */
void Dri_TIM3_SetDuty(uint16_t ccr); /* 改占空比：CCR1 = ccr（0~999） */

#endif
