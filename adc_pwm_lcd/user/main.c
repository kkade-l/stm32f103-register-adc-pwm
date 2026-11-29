#include "stm32f10x.h"
#include "clock.h"
#include "adc.h"
#include "tim3.h"
#include "delay.h"
#include <stdio.h>

/**
 * 综合工程：ADC 电位器调速 + PWM 呼吸灯 + LCD 显示频率和占空比
 *
 * 整条信号链（大白话）：
 *   旋钮转 → PA1 电压变 → ADC 读成 0~4095 的数
 *         → 按比例换成 0~999（先乘后除！）
 *         → 写进 TIM3->CCR1 → PA6 方波占空比变 → 灯亮度变
 *         → 同时把频率和占空比用 sprintf 拼成字符串刷到 LCD
 */
int main(void)
{
    uint16_t adc;   /* ADC 读到的码值：0~4095 */
    uint16_t ccr;   /* 映射后的占空比值：0~999 */
    uint32_t duty;  /* 占空比百分比：0~99 */
    char     buf[32]; /* sprintf 拼字符串的临时缓冲区 */

    /* 1. 系统时钟 72MHz：一切外设的时间基准，必须最先做 */
    Dri_Clock_Init72M();

    /* 2. ADC1 通道 1（PA1）：准备读电位器 */
    Dri_ADC_Init();

    /* 3. TIM3_CH1（PA6）PWM：PSC=71, ARR=999 → 频率固定 1kHz */
    Dri_TIM3_PWM_Init();

 

    while (1) {
        /* 5. 读电位器：0~4095 */
        adc = Dri_ADC_Read();

        /* 6. 映射成 CCR：0~999
           大白话：先乘后除，不然整数除法会先截断成 0 或 1 */
        ccr = (uint16_t)((uint32_t)adc * 999u / 4095u);

        /* 7. 改占空比：改 CCR 就是调灯亮度；ARR 定死 → 频率不变 */
        Dri_TIM3_SetDuty(ccr);

        /* 8. 算占空比百分比：ccr/1000×100 */
        duty = (uint32_t)ccr * 100u / 999u;

    
    }
}
