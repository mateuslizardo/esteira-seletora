#include <avr/io.h>
#include <avr/interrupt.h>

#include "../include/uart.h"

/* Filas circulares: o tamanho precisa ser potencia de 2 (no maximo 128). */
#define UART_RX_TAMANHO 64U
#define UART_TX_TAMANHO 128U

static volatile char rx_fila[UART_RX_TAMANHO];
static volatile uint8_t rx_entrada = 0;
static volatile uint8_t rx_saida = 0;

static volatile char tx_fila[UART_TX_TAMANHO];
static volatile uint8_t tx_entrada = 0;
static volatile uint8_t tx_saida = 0;

void uart_init(uint32_t baud)
{
    uint16_t ubrr;

    /* UART assincrona em 8 bits, sem paridade e com 1 stop bit (8N1). */
    ubrr = (uint16_t)((F_CPU / 16UL / baud) - 1UL);

    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)ubrr;

    UCSR0A = 0;
    UCSR0B = (1 << TXEN0) | (1 << RXEN0) | (1 << RXCIE0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void uart_putchar(char caractere)
{
    uint8_t proxima = (tx_entrada + 1U) & (UART_TX_TAMANHO - 1U);

    /* So espera se a fila encher; a interrupcao abaixo a esvazia. */
    while (proxima == tx_saida) {
    }

    tx_fila[tx_entrada] = caractere;
    tx_entrada = proxima;
    UCSR0B |= (1 << UDRIE0);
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
    return (rx_entrada != rx_saida) ? 1U : 0U;
}

int16_t uart_getchar(void)
{
    char caractere;

    if (!uart_available()) {
        return -1;
    }

    caractere = rx_fila[rx_saida];
    rx_saida = (rx_saida + 1U) & (UART_RX_TAMANHO - 1U);
    return (int16_t)(uint8_t)caractere;
}

/* Guarda cada byte assim que chega, mesmo com o loop principal ocupado. */
ISR(USART_RX_vect)
{
    char caractere = (char)UDR0;
    uint8_t proxima = (rx_entrada + 1U) & (UART_RX_TAMANHO - 1U);

    if (proxima != rx_saida) {
        rx_fila[rx_entrada] = caractere;
        rx_entrada = proxima;
    }
}

ISR(USART_UDRE_vect)
{
    if (tx_entrada == tx_saida) {
        UCSR0B &= ~(1 << UDRIE0);
    } else {
        UDR0 = (uint8_t)tx_fila[tx_saida];
        tx_saida = (tx_saida + 1U) & (UART_TX_TAMANHO - 1U);
    }
}
