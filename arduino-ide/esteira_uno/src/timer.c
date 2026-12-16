#include <avr/io.h>
#include <avr/interrupt.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "../include/timer.h"

volatile uint8_t flag_speed_sample = 0;
volatile uint8_t flag_pid = 0;
volatile uint8_t flag_telemetria = 0;

static volatile uint32_t millis_contador = 0;

void timer_init(void)
{
    /* Timer0 em CTC gera uma interrupcao a cada 1 ms com F_CPU de 16 MHz. */
    TCCR0A = 0;
    TCCR0B = 0;
    TCNT0 = 0;

    OCR0A = (uint8_t)((F_CPU / 64UL / 1000UL) - 1UL);
    TCCR0A |= (1 << WGM01);
    TCCR0B |= (1 << CS01) | (1 << CS00);
    TIMSK0 |= (1 << OCIE0A);
}

uint32_t timer_millis(void)
{
    uint32_t valor;

    /* A leitura de 32 bits precisa ser atomica em um AVR de 8 bits. */
    uint8_t sreg = SREG;
    cli();
    valor = millis_contador;
    SREG = sreg;

    return valor;
}

ISR(TIMER0_COMPA_vect)
{
    static uint16_t contador_pid = 0;
    static uint16_t contador_speed_sample = 0;
    static uint16_t contador_telemetria = 0;

    millis_contador++;

    /* As flags desacoplam os periodos das tarefas do loop principal. */
    contador_speed_sample++;
    if (contador_speed_sample >= SPEED_SAMPLE_MS) {
        contador_speed_sample = 0;
        flag_speed_sample = 1;
    }

    contador_pid++;
    if (contador_pid >= PID_PERIODO_MS) {
        contador_pid = 0;
        flag_pid = 1;
    }

    contador_telemetria++;
    if (contador_telemetria >= TELEMETRIA_PERIODO_MS) {
        contador_telemetria = 0;
        flag_telemetria = 1;
    }
}
