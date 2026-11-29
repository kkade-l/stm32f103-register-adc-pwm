#include "delay.h"

void delay_us(uint16_t us){
    // 一个"台阶"需要 1/72 us
    // 因此如果需要10us。则需要 72 * 10 个台阶
    SysTick->LOAD = 72 * us ;
    SysTick->VAL = 0 ;
    // 5 -> 101
    // clksource:1   tickint:0  enable:1
    SysTick->CTRL = 5 ;

    // 不断的循环判断countflag标志位有没有被置一
    // 如果被置一，则说明已经到底了，指定的时间已经消耗完了
    // 应该停止systick定时器
    while( !(SysTick->CTRL & SysTick_CTRL_COUNTFLAG) );
    SysTick->CTRL &=~ SysTick_CTRL_ENABLE ;
}

void delay_ms(uint16_t ms){
    while (ms--){
        delay_us(1000);
    }
}

void delay_s(uint16_t s){
    while(s--){
        delay_ms(1000);
    }
}

