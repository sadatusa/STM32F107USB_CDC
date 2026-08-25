#include "usart.h"
#include "stm32f1xx_hal.h"
#include "usbd_cdc_if.h"

void usart1_init(uint32_t pclk2_hz, uint32_t baudrate)
{
    // Enable GPIOA and USART1 clock
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;

    // Configure PA9 (TX) as Alternate Function Push-Pull (0xB: Mode=11 50MHz, CNF=10 AF PP)
    GPIOA->CRH &= ~(0xF << 4); // Clear PA9 config (bits 4..7)
    GPIOA->CRH |=  (0xB << 4); // Set PA9 AF PP

    // Configure PA10 (RX) as Input Floating (0x4: Mode=00 Input, CNF=01 Floating)
    GPIOA->CRH &= ~(0xF << 8); // Clear PA10 config (bits 8..11)
    GPIOA->CRH |=  (0x4 << 8); // Set PA10 Input Floating

    // Calculate and set Baud Rate Register
    uint32_t brr = (pclk2_hz + (baudrate / 2U)) / baudrate;
    USART1->BRR = brr;

    // Enable Transmitter, Receiver and USART1
    USART1->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void usart1_send_char(char ch)
{
    // Wait until transmit data register is empty
    while (!(USART1->SR & USART_SR_TXE));
    USART1->DR = (uint8_t)ch;
}

void usart1_send_string(const char *str)
{
    while (*str) {
        usart1_send_char(*str++);
    }
}

int __io_putchar(int ch)
{
    uint8_t c = (uint8_t)ch;
    usart1_send_char((char)c);
    CDC_Transmit_FS(&c, 1);
    return ch;
}



