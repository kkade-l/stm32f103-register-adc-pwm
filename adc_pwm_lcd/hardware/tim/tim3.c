#include "tim3.h"

/**
 * TIM3 通道 1（PA6）输出 PWM，呼吸灯用。
 *
 * 参数计算：
 *   TIM3 时钟 = 72MHz（APB1=36MHz 分频≠1，定时器自动 ×2）
 *   一步时间 = (PSC+1)/72M = 72/72M = 1us
 *   频率 f   = 72M / ((71+1)×(999+1)) = 1kHz
 *   占空比   = CCR / (ARR+1) = CCR / 1000
 *
 * 寄存器位置：RCC 0x40021000(APB2ENR+0x18, APB1ENR+0x1C)
 *             GPIOA 0x40010800(CRL+0x00)
 *             TIM3 0x40000400(CR1+0x00, CCMR1+0x18, CCER+0x20,
 *                             PSC+0x28, ARR+0x2C, CCR1+0x34)
 *
 * 写法参照 TIM2 呼吸灯例程
 *           （TIM2 换 TIM3、CH2 换 CH1，写法一模一样）
 */
void Dri_TIM3_PWM_Init(void)
{
    /* 1. 开 TIM3 时钟（TIM3 挂在 APB1 总线上）
       手册：参考手册 p73（TIM3EN） */
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    /* 2. 开 GPIOA 时钟（PA6 在 GPIOA 上）；手册：参考手册 p71（IOPAEN） */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

    /* 3. PA6 配成"复用推挽输出 50MHz"：MODE6=11，CNF6=10
       大白话：PWM 是定时器的复用功能，要让定时器来驱动这个脚
       手册：参考手册 p113 */
    GPIOA->CRL |= (GPIO_CRL_MODE6 | GPIO_CRL_CNF6_1);
    GPIOA->CRL &= ~GPIO_CRL_CNF6_0;

    /* 4. 关 ARR 缓冲（ARPE=0）
       大白话：ARR 设成 999 后就不改了，不需要缓冲
       */
    TIM3->CR1 &= ~TIM_CR1_ARPE;

    /* 5. 向上计数（DIR=0）：0→1→2…→999→0
       手册：参考手册 p282（DIR） */
    TIM3->CR1 &= ~TIM_CR1_DIR;

    /* 6. 关单脉冲模式（OPM=0）
       大白话：要连续输出方波，不是只打一个脉冲
       手册：参考手册 p282（OPM） */
    TIM3->CR1 &= ~TIM_CR1_OPM;

    /* 7. CH1 设为"输出比较"模式（CC1S=00）
       手册：参考手册 p288（CC1S） */
    TIM3->CCMR1 &= ~TIM_CCMR1_CC1S;

    /* 8. 打开 CCR1 预装载（OC1PE=1）
       大白话：新占空比先放缓冲区，等本周期结束才生效，波形不出毛刺
       手册：参考手册 p289（OC1PE） */
    TIM3->CCMR1 |= TIM_CCMR1_OC1PE;

    /* 9. OC1M=110 → PWM 模式 1：CNT < CCR 时输出高电平
       手册：参考手册 p289（OC1M，110=PWM模式1）
       */
    TIM3->CCMR1 |= (TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1);
    TIM3->CCMR1 &= ~TIM_CCMR1_OC1M_0;

    /* 10. 输出极性 CC1P=0：高电平有效
        手册：参考手册 p292（CC1P） */
    TIM3->CCER &= ~TIM_CCER_CC1P;

    /* 11. 使能通道 1 输出（CC1E=1）：允许波形从 PA6 出来
        手册：参考手册 p292（CC1E） */
    TIM3->CCER |= TIM_CCER_CC1E;

    /* 12. 时基三要素之一：计数器从 0 开始
        */
    TIM3->CNT = 0;

    /* 13. 预分频 PSC=71 → 计数一步 1us（72M/(71+1)=1MHz）
        手册：参考手册 p293（TIMx_PSC） */
    TIM3->PSC = 71;

    /* 14. 自动重装载 ARR=999 → 周期 1000 步 = 1ms → 频率 1kHz
        大白话：ARR 定死，频率就固定；之后只改 CCR 调亮度
        手册：参考手册 p293（TIMx_ARR） */
    TIM3->ARR = 999;

    /* 15. 初始占空比 0（灯灭），运行中用 Dri_TIM3_SetDuty 改
        手册：参考手册 p293（TIMx_CCR1） */
    TIM3->CCR1 = 0;

    /* 16. 启动计数器（CEN=1）：开始数数、出波形
        手册：参考手册 p283（CEN） */
    TIM3->CR1 |= TIM_CR1_CEN;
}

void Dri_TIM3_SetDuty(uint16_t ccr)
{
    /* 指针改寄存器：新占空比 = ccr/1000
       大白话：改 CCR 就是调灯亮度；频率由 ARR 定死，不受影响
       手册：参考手册 p293（TIMx_CCR1） */
    TIM3->CCR1 = ccr;
}
