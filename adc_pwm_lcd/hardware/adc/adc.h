#ifndef __ADC_H
#define __ADC_H

#include "stm32f10x.h"

void     Dri_ADC_Init(void);   /* ADC1 通道1(PA1)：单次软件触发，55.5周期采样 */
uint16_t Dri_ADC_Read(void);   /* 启动一次转换并读回 0~4095 */

#endif
