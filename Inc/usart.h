#ifndef USART_H
#define USART_H

#include <stdint.h>

void usart1_init(uint32_t pclk2_hz, uint32_t baudrate);
void usart1_send_char(char ch);
void usart1_send_string(const char *str);

#endif /* USART_H */
