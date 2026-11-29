#include "clock.h"

/**
 * 把系统时钟配成 72MHz（参照 ST 标准库 SetSysClockTo72() 的流程，逐行注释）
 *
 * 一句话原理：8MHz 晶振 → PLL 乘 9 → 72MHz → 分给 AHB/APB1/APB2
 *   时钟树：HSE 8M → PLL×9 → SYSCLK 72M
 *           AHB=72M；APB2=72M(÷1)；APB1=36M(÷2)
 *           TIM3 在 APB1 上，但定时器时钟自动 ×2 = 72M
 *
 * 参考：ST 标准库 system_stm32f10x.c 的 SetSysClockTo72()
 *       参考手册 第6章 RCC p56-63
 */
void Dri_Clock_Init72M(void)
{
    /* 1. 打开外部 8MHz 晶振（HSEON 位写 1）
       大白话：先让晶振"振起来"；手册：参考手册 p61 */
    RCC->CR |= RCC_CR_HSEON;

    /* 2. 等晶振稳定（HSERDY 被硬件置 1）
       大白话：晶振起振要时间，没稳之前不能用；手册：参考手册 p60 */
    while ((RCC->CR & RCC_CR_HSERDY) == 0);

    /* 3. 打开 Flash 预取缓冲（PRFTBE=1）：提前取指令，跑得更快
       参考：system_stm32f10x.c 的 SetSysClockTo72() */
    FLASH->ACR |= FLASH_ACR_PRFTBE;

    /* 4. 设 Flash 等待周期 = 2（先把 LATENCY 3 位清 0，再写 010）
       大白话：72MHz 太快，Flash 读得慢，CPU 要等它 2 拍，否则读错
       参考：system_stm32f10x.c 的 SetSysClockTo72() */
    FLASH->ACR &= ~FLASH_ACR_LATENCY;
    FLASH->ACR |=  FLASH_ACR_LATENCY_2;

    /* 5. AHB 不分频（HPRE=0000）：HCLK = SYSCLK = 72MHz
       手册：参考手册 p63（HPRE） */
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;

    /* 6. APB2 不分频（PPRE2=000）：PCLK2 = 72MHz，GPIO/ADC 挂这条总线
       手册：参考手册 p63（PPRE2） */
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;

    /* 7. APB1 二分频（PPRE1=100）：PCLK1 = 36MHz
       大白话：APB1 上限 36M；TIM3 挂 APB1，但定时器时钟自动 ×2 = 72M
       手册：参考手册 p56（定时器时钟规则）、p63（PPRE1） */
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;

    /* 8. 把 PLL 三个配置位先清 0（PLLSRC/PLLXTPRE/PLLMULL）
       大白话：改配置前先擦干净，防止旧值残留；手册：参考手册 p62 */
    RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);

    /* 9. PLL 输入源选 HSE（晶振），倍频 9 → 8MHz × 9 = 72MHz
       手册：参考手册 p62（PLLSRC、PLLMUL） */
    RCC->CFGR |= (RCC_CFGR_PLLSRC_HSE | RCC_CFGR_PLLMULL9);

    /* 10. 打开 PLL（PLLON=1）；手册：参考手册 p60 */
    RCC->CR |= RCC_CR_PLLON;

    /* 11. 等 PLL 锁定（PLLRDY=1）
        大白话：PLL 没锁定就切过去，时钟会乱；手册：参考手册 p60 */
    while ((RCC->CR & RCC_CR_PLLRDY) == 0);

    /* 12. 把系统时钟源切到 PLL（SW[1:0]=10）；手册：参考手册 p63 */
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |=  RCC_CFGR_SW_PLL;

    /* 13. 等切换完成（SWS[1:0]=10，硬件确认真的切过去了）；手册：参考手册 p63 */
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}
