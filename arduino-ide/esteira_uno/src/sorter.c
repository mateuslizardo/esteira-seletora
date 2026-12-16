#include <avr/io.h>
#include <avr/interrupt.h>

#include "../include/sorter.h"
#include "../include/pwm.h"
#include "../include/timer.h"
#include "../include/config.h"

#define SORTER_ESTADO_ESPERANDO 0
#define SORTER_ESTADO_AGUARDANDO_ACIONAMENTO 1
#define SORTER_ESTADO_ACIONANDO_SERVO 2

static volatile uint8_t sorter_estado = SORTER_ESTADO_ESPERANDO;
static volatile uint8_t peca_detectada = 0;
static uint32_t sorter_tempo_inicio = 0;
static uint16_t quantidade_pecas = 0;

void sorter_init(void)
{
    DDRB |= (1 << CONFIG_PIN_LED_D12);
    PORTB &= ~(1 << CONFIG_PIN_LED_D12);

    DDRD &= ~(1 << CONFIG_PIN_LM393_D2);
    PORTD |= (1 << CONFIG_PIN_LM393_D2);

    /* A saida digital DO do HW-201 fica baixa quando detecta presenca. */
    EICRA |= (1 << ISC01);
    EICRA &= ~(1 << ISC00);
    EIFR |= (1 << INTF0);
    EIMSK |= (1 << INT0);

    sorter_estado = SORTER_ESTADO_ESPERANDO;
    peca_detectada = 0;
    sorter_tempo_inicio = 0;
    quantidade_pecas = 0;
}

void sorter_atualiza(void)
{
    uint32_t tempo_atual;
    uint8_t flag_peca;
    uint8_t sreg = SREG;

    cli();
    flag_peca = peca_detectada;
    peca_detectada = 0;
    SREG = sreg;

    if (sorter_estado == SORTER_ESTADO_ESPERANDO && flag_peca) {
        PORTB |= (1 << CONFIG_PIN_LED_D12);
        sorter_estado = SORTER_ESTADO_AGUARDANDO_ACIONAMENTO;
        sorter_tempo_inicio = timer_millis();
        quantidade_pecas++;
    }

    tempo_atual = timer_millis();

    if (sorter_estado == SORTER_ESTADO_AGUARDANDO_ACIONAMENTO) {
        if ((tempo_atual - sorter_tempo_inicio) >= CONFIG_SORTER_DELAY_MS) {
            pwm_servo_set(CONFIG_SORTER_SERVO_PUSH_ANGLE);
            sorter_estado = SORTER_ESTADO_ACIONANDO_SERVO;
            sorter_tempo_inicio = tempo_atual;
        }
    } else if (sorter_estado == SORTER_ESTADO_ACIONANDO_SERVO) {
        if ((tempo_atual - sorter_tempo_inicio) >= CONFIG_SORTER_DURACAO_SERVO_MS) {
            pwm_servo_set(90);
            PORTB &= ~(1 << CONFIG_PIN_LED_D12);
            sorter_estado = SORTER_ESTADO_ESPERANDO;
        }
    }
}

uint8_t sorter_sensor_ativo(void)
{
    return !(PIND & (1 << CONFIG_PIN_LM393_D2));
}

uint16_t sorter_contar_pecas(void)
{
    return quantidade_pecas;
}

ISR(INT0_vect)
{
    if (sorter_estado == SORTER_ESTADO_ESPERANDO) {
        peca_detectada = 1;
    }
}
