#include "adc.h"

/**
 * ADC1 通道 1（PA1），把 0~3.3V 转成 0~4095。
 *
 * 物理底层：
 *   - 12 位 ADC = 4096 级；码值 D = Vin/3.3V × 4095
 *   - 逐次逼近：二分法猜电压，12 位比较 12 次
 *   - 采样电容要通过信号源内阻充电（RC），电位器阻抗大 → 采样时间要长，
 *     所以选 55.5 周期（SMP1=101）
 *   - ADCCLK = PCLK2/6 = 72/6 = 12MHz（≤14MHz）
 *
 * 寄存器位置：RCC 0x40021000(APB2ENR+0x18, CFGR+0x04)
 *             GPIOA 0x40010800(CRL+0x00)
 *             ADC1 0x40012400(SR+0x00, CR2+0x08, SMPR2+0x10, SQR3+0x34, DR+0x4C)
 */
void Dri_ADC_Init(void)
{
    /* 1. 开 GPIOA 时钟（PA1 在 GPIOA 上）
       大白话：先给引脚所在端口"通电"；手册：参考手册 p71（IOPAEN） */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

    /* 2. 开 ADC1 时钟；手册：参考手册 p71（ADC1EN） */
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* 3. PA1 配成"模拟输入"：MODE1=00，CNF1=00（把 PA1 的 4 位全清 0）
       大白话：ADC 要直接量引脚电压，所以这脚既不能输出、也不能上拉下拉
       手册：参考手册 p113（CRL 的 MODE/CNF 表） */
    GPIOA->CRL &= ~(GPIO_CRL_MODE1 | GPIO_CRL_CNF1);

    /* 4. ADC 时钟 = PCLK2 / 6 = 72/6 = 12MHz
       大白话：ADC 最高只能 14MHz；72÷4=18 超了，÷6=12 正好
       手册：参考手册 p62（ADCPRE）；数据手册 第72页（fADC=14MHz） */
    RCC->CFGR &= ~RCC_CFGR_ADCPRE;
    RCC->CFGR |=  RCC_CFGR_ADCPRE_DIV6;

    /* 5. 通道 1 采样时间 = 55.5 周期（SMP1=101）
       大白话：电位器电阻大，内部采样电容充电慢，多给点时间才充得满
       手册：参考手册 p175（SMPR2，101=55.5 周期） */
    ADC1->SMPR2 &= ~ADC_SMPR2_SMP1;
    ADC1->SMPR2 |= (ADC_SMPR2_SMP1_0 | ADC_SMPR2_SMP1_2);

    /* 6. 规则序列第 1 个转换 = 通道 1（SQ1[4:0]=1）
       手册：参考手册 p178（SQR3） */
    ADC1->SQR3 &= ~ADC_SQR3_SQ1;
    ADC1->SQR3 |= (1u << 0);

    /* 7. 软件触发：关外部触发（EXTTRIG=0），触发源选 SWSTART（EXTSEL=111）
       大白话：不用定时器触发，每次由软件下命令"开始转换"
       手册：参考手册 p173-174（EXTTRIG/EXTSEL，111=SWSTART）
       */
    ADC1->CR2 &= ~ADC_CR2_EXTTRIG;
    ADC1->CR2 |=  ADC_CR2_EXTSEL;

    /* 8. ADC 上电（ADON=1），然后等内部电路稳定
       手册：参考手册 p175（ADON） */
    ADC1->CR2 |= ADC_CR2_ADON;
    for (volatile int i = 0; i < 1000; i++);

    /* 9. 校准（CAL=1 开始，硬件算完自动把 CAL 清 0）
       大白话：每颗芯片模拟电路有微小误差，校准后读数更准
       手册：参考手册 p174（CAL） */
    ADC1->CR2 |= ADC_CR2_CAL;
    while ((ADC1->CR2 & ADC_CR2_CAL) != 0);
}

uint16_t Dri_ADC_Read(void)
{
    /* 1. 软件启动一次转换（SWSTART=1）；手册：参考手册 p173（SWSTART） */
    ADC1->CR2 |= ADC_CR2_SWSTART;

    /* 2. 等转换完成（EOC=1）
       大白话：转换要花时间，没结束就去读会拿到旧数据
       手册：参考手册 p170（EOC） */
    while ((ADC1->SR & ADC_SR_EOC) == 0);

    /* 3. 读结果，只取低 12 位（0~4095）；手册：参考手册 p179（DR） */
    return (uint16_t)(ADC1->DR & 0x0FFF);
}
