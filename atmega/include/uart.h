#ifndef UART_H
#define UART_H

#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* Configura a UART assincrona em 8N1 na velocidade informada. */
void uart_init(uint32_t baud);
/* Enfileira um caractere para envio; requer interrupcoes habilitadas (sei). */
void uart_putchar(char caractere);
/* Envia uma string terminada em NUL. */
void uart_print(const char *texto);
/* Retorna 1 se houver um byte recebido disponivel; caso contrario, 0. */
uint8_t uart_available(void);
/* Retorna o byte recebido ou -1 quando nao ha dados disponiveis. */
int16_t uart_getchar(void);

#endif
