#ifndef DELAY_H
#define DELAY_H

#include <stdint.h>

void delay_init(uint32_t sys_clk_hz);
void delay_ms(uint32_t ms);
void delay_us(uint32_t us);

#endif /* DELAY_H */
