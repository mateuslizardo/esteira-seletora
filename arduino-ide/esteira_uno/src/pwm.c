#include <avr/io.h>
#include <stdint.h>

#include "../include/pwm.h"

#define PWM_MOTOR_PIN_D11 (1 << PB3)
#define PWM_MOTOR_DIRECAO_1 (1 << PD4)
#define PWM_MOTOR_DIRECAO_2 (1 << PD5)

/* Faixa completa de um micro servo comum (SG90): 0 a 180 graus. */
#define SERVO_MIN_US 500U
#define SERVO_MAX_US 2500U
#define SERVO_PERIODO_US 20000U

void pwm_init(void)
{
    /* Timer2: PWM rapido do motor no pino D11/OC2A. */
    DDRB |= PWM_MOTOR_PIN_D11;
    TCCR2A = 0;
    TCCR2B = 0;
    TCNT2 = 0;
    OCR2A = 0;

    TCCR2A |= (1 << COM2A1);
    TCCR2A |= (1 << WGM21) | (1 << WGM20);
    TCCR2B |= (1 << CS22);

    /* Timer1: PWM a 50 Hz no pino D9/OC1A. */
    DDRB |= (1 << PB1);
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;

    ICR1 = 39999U;
    OCR1A = 3000U;

    TCCR1A |= (1 << COM1A1);
    TCCR1A |= (1 << WGM11);
    TCCR1B |= (1 << WGM13) | (1 << WGM12);
    TCCR1B |= (1 << CS11);

    /* Pinos de direcao do L298N. */
    DDRD |= PWM_MOTOR_DIRECAO_1 | PWM_MOTOR_DIRECAO_2;
    PORTD &= ~(PWM_MOTOR_DIRECAO_1 | PWM_MOTOR_DIRECAO_2);

    pwm_servo_set(90);
}

void pwm_motor_set(float saida)
{
    int32_t valor;

    /* O sinal define o sentido da ponte H; o modulo define o duty cycle. */
    if (saida < 0) {
        PORTD &= ~PWM_MOTOR_DIRECAO_1;
        PORTD |= PWM_MOTOR_DIRECAO_2;
        valor = (int32_t)(-saida);
    } else {
        PORTD |= PWM_MOTOR_DIRECAO_1;
        PORTD &= ~PWM_MOTOR_DIRECAO_2;
        valor = (int32_t)saida;
    }

    if (valor > 255) {
        valor = 255;
    } else if (valor < 0) {
        valor = 0;
    }

    OCR2A = (uint8_t)valor;
}

void pwm_servo_set(uint8_t angulo)
{
    uint32_t pulso_us;
    uint32_t ticks;

    if (angulo > 180) {
        angulo = 180;
    }

    /* Converte o angulo em pulso de 0,5-2,5 ms dentro do periodo de 20 ms. */
    pulso_us = SERVO_MIN_US;
    pulso_us += ((uint32_t)angulo * (SERVO_MAX_US - SERVO_MIN_US)) / 180U;

    ticks = ((uint32_t)pulso_us * 2UL) / 1U;
    if (ticks > 39999U) {
        ticks = 39999U;
    }

    OCR1A = (uint16_t)ticks;
}
