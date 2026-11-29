#ifndef PWM_H
#define PWM_H

#include <stdint.h>

void pwm_init(void);
void pwm_motor_set(float saida);
void pwm_servo_set(uint8_t angulo);

#endif
