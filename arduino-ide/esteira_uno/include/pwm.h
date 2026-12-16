#ifndef PWM_H
#define PWM_H

#include <stdint.h>

/* Configura os timers, pinos PWM, ponte H e posiciona o servo ao centro. */
void pwm_init(void);
/* Define sentido e duty cycle do motor a partir de uma saida PID assinada. */
void pwm_motor_set(float saida);
/* Define o angulo do servo em graus, limitado ao intervalo de 0 a 180. */
void pwm_servo_set(uint8_t angulo);

#endif
