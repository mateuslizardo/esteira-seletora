#include <avr/io.h>

#include "../include/uart.h"

void uart_init(uint32_t baud)
{
    uint16_t ubrr;

    /* UART assincrona em 8 bits, sem paridade e com 1 stop bit (8N1). */
    ubrr = (uint16_t)((F_CPU / 16UL / baud) - 1UL);

    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)ubrr;

    UCSR0A = 0;
    UCSR0B = (1 << TXEN0) | (1 << RXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void uart_putchar(char caractere)
{
    while (!(UCSR0A & (1 << UDRE0))) {
    }

    UDR0 = (uint8_t)caractere;
}

void uart_print(const char *texto)
{
    while (*texto != '\0') {
        uart_putchar(*texto);
        texto++;
    }
}

uint8_t uart_available(void)
{
    return (UCSR0A & (1 << RXC0)) ? 1U : 0U;
}

int16_t uart_getchar(void)
{
    if (!uart_available()) {
        return -1;
    }

    return (int16_t)UDR0;
}
