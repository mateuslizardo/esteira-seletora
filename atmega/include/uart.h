#ifndef UART_H
#define UART_H

#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

void uart_init(uint32_t baud);
void uart_putchar(char caractere);
void uart_print(const char *texto);
uint8_t uart_available(void);
int16_t uart_getchar(void);

#endif
