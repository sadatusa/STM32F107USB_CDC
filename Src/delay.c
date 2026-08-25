#include "delay.h"
#include "stm32f1xx_hal.h"

static volatile uint32_t cycles_per_us = 72; // Default 72 MHz

void delay_init(uint32_t sys_clk_hz)
{
    cycles_per_us = sys_clk_hz / 1000000UL;
    if (cycles_per_us == 0) {
        cycles_per_us = 1;
    }
}

void delay_us(uint32_t us)
{
    if (us == 0) return;
    
    // NOP cycle delay for microsecond precision without disrupting SysTick/HAL
    uint32_t count = us * (cycles_per_us / 6U);
    while (count--) {
        __NOP();
    }
}

void delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}
