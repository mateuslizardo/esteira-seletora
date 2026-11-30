#include <avr/io.h>
#include <avr/interrupt.h>

#include "../include/sorter.h"
#include "../include/adc.h"
#include "../include/pwm.h"
#include "../include/timer.h"

#define SORTER_ESTADO_ESPERANDO 0
#define SORTER_ESTADO_LENDO_LDR 1
#define SORTER_ESTADO_ACIONANDO_SERVO 2

#define SORTER_DELAY_MS 100U
#define SORTER_DURACAO_SERVO_MS 500U

static volatile uint8_t sorter_estado = SORTER_ESTADO_ESPERANDO;
static volatile uint8_t peca_detectada = 0;
static volatile uint32_t sorter_tempo_inicio = 0;

static uint16_t limiar_ldr = SORTER_LIMIAR_PADRAO;
static uint16_t quantidade_brancas = 0;
static uint16_t quantidade_pretas = 0;

void sorter_init(void)
{
    DDRB |= (1 << SORTER_LED_BRANCO);
    PORTB &= ~(1 << SORTER_LED_BRANCO);

    DDRD &= ~(1 << PD2);
    PORTD |= (1 << PD2);

    EICRA &= ~(1 << ISC01);
    EICRA |= (1 << ISC00);
    EIMSK |= (1 << INT0);

    sorter_estado = SORTER_ESTADO_ESPERANDO;
    peca_detectada = 0;
    sorter_tempo_inicio = 0;
}

void sorter_atualiza(void)
{
    uint16_t leitura_ldr;
    uint32_t tempo_atual;
    uint8_t flag_peca;

    uint8_t sreg = SREG;
    cli();
    flag_peca = peca_detectada;
    peca_detectada = 0;
    SREG = sreg;

    /* A ISR apenas sinaliza a deteccao; a maquina de estados faz o restante aqui. */
    if (sorter_estado == SORTER_ESTADO_ESPERANDO && flag_peca) {
        PORTB |= (1 << SORTER_LED_BRANCO);
        sorter_estado = SORTER_ESTADO_LENDO_LDR;
        sorter_tempo_inicio = timer_millis();
    }

    tempo_atual = timer_millis();

    if (sorter_estado == SORTER_ESTADO_LENDO_LDR) {
        if ((tempo_atual - sorter_tempo_inicio) >= SORTER_DELAY_MS) {
            leitura_ldr = adc_ler_ldr();

            /* Leitura acima do limiar identifica a peca como branca. */
            if (leitura_ldr >= limiar_ldr) {
                pwm_servo_set(45);
                quantidade_brancas++;
            } else {
                pwm_servo_set(135);
                quantidade_pretas++;
            }

            sorter_estado = SORTER_ESTADO_ACIONANDO_SERVO;
            sorter_tempo_inicio = tempo_atual;
        }
    } else if (sorter_estado == SORTER_ESTADO_ACIONANDO_SERVO) {
        if ((tempo_atual - sorter_tempo_inicio) >= SORTER_DURACAO_SERVO_MS) {
            pwm_servo_set(90);
            PORTB &= ~(1 << SORTER_LED_BRANCO);
            sorter_estado = SORTER_ESTADO_ESPERANDO;
        }
    }
}

void sorter_definir_limiar(uint16_t limiar)
{
    limiar_ldr = limiar;
}

uint16_t sorter_ler_limiar(void)
{
    return limiar_ldr;
}

uint16_t sorter_contar_brancas(void)
{
    return quantidade_brancas;
}

uint16_t sorter_contar_pretas(void)
{
    return quantidade_pretas;
}

ISR(INT0_vect)
{
    peca_detectada = 1;
}
