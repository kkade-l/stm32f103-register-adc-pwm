#include "delay.h"

/**
 * 延时原理（物理）：
 * SysTick 是一个 24 位递减计数器，时钟源 = AHB = 72MHz。
 * 计数一步 = 1/72 us，所以计 72 步 = 1us。
 * 把 LOAD 设为 72*us，计数器从 LOAD 减到 0 正好用 us 微秒。
 *
 * 【寄存器位置速查】
 *   SysTick 是 Cortex-M3 内核外设（不在 STM32F10x 参考手册里）
 *   基址 0xE000E010：CTRL +0x00，LOAD +0x04，VAL +0x08
 *   参考：Cortex-M3 编程手册 SysTick 章节（24 位递减计数器）
 */
void Dri_Delay_us(uint32_t us)
{
    if (us == 0) return;

    /* ── SysTick->LOAD @ 0xE000E010 + 0x04 ─────────────────────────
     * 重装载值 = 72*us（72MHz 下一步 1/72us） */
    SysTick->LOAD = 72 * us;

    /* ── SysTick->VAL @ 0xE000E010 + 0x08 ─────────────────────────
     * 当前值清 0（写任意值都清 0） */
    SysTick->VAL  = 0;

    /* ── SysTick->CTRL @ 0xE000E010 + 0x00 ─────────────────────────
     * ENABLE(bit0)=1 开计数器；CLKSOURCE(bit2)=0 → 用 AHB 72MHz */
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk;

    /* COUNTFLAG(bit16)：计数减到 0 时硬件置 1，等它 */
    while (!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));

    SysTick->CTRL = 0;            /* 关计数器 */
}

void Dri_Delay_ms(uint32_t ms)
{
    while (ms--) Dri_Delay_us(1000);
}

void Dri_Delay_Init(void)
{
    SysTick->CTRL = 0;            /* 先关掉，用时再开 */
}
