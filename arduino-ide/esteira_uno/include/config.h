#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* Pinos de sensores e LED */
#define CONFIG_PIN_LM393_D2 PD2
#define CONFIG_PIN_AS5600_A1 1U
#define CONFIG_PIN_LED_D12 PB4

/* Faixa ADC de uma volta completa do AS5600; o offset angular nao altera a velocidade. */
#ifndef CONFIG_AS5600_ADC_MIN
#define CONFIG_AS5600_ADC_MIN 102U
#endif
#ifndef CONFIG_AS5600_ADC_MAX
#define CONFIG_AS5600_ADC_MAX 921U
#endif
/* Use a reducao mecanica quando o AS5600 estiver no eixo do motor, antes da caixa. */
#define CONFIG_AS5600_REDUCAO 1.0f
#define CONFIG_RPM_SETPOINT_INICIAL 0.0f
/* Maior setpoint que o encoder permite escolher. */
#define CONFIG_RPM_SETPOINT_MAX 500.0f

/* Encoder rotativo */
#define CONFIG_PIN_ENCODER_D6 PD6
#define CONFIG_PIN_ENCODER_D7 PD7
#define CONFIG_PIN_ENCODER_D8 PB0

/* LCD I2C */
#define CONFIG_PIN_LCD_SDA PC4
#define CONFIG_PIN_LCD_SCL PC5

/* Motor DC e ponte H L298N */
#define CONFIG_PIN_MOTOR_PWM_D11 PB3
#define CONFIG_PIN_MOTOR_D4 PD4
#define CONFIG_PIN_MOTOR_D5 PD5

/* Servo */
#define CONFIG_PIN_SERVO_D9 PB1

/* UART */
#define CONFIG_UART_BAUD 9600UL

/* Períodos */
#define CONFIG_TIMER_TICK_MS 1U
#define CONFIG_SPEED_SAMPLE_MS 5U
#define CONFIG_PID_PERIODO_MS 50U
#define CONFIG_TELEMETRIA_PERIODO_MS 200U

/* PID */
#define CONFIG_PID_KP_INICIAL 1.0f
#define CONFIG_PID_KI_INICIAL 0.1f
#define CONFIG_PID_KD_INICIAL 0.0f
#define CONFIG_PID_SAIDA_MIN 0.0f
#define CONFIG_PID_SAIDA_MAX 255.0f

/* Acionamento do servo apos deteccao de presenca */
#define CONFIG_SORTER_DELAY_MS 100U
#define CONFIG_SORTER_DURACAO_SERVO_MS 500U
/* Repouso em 90 graus; 23 desloca o braco cerca de 67 graus. */
#define CONFIG_SORTER_SERVO_PUSH_ANGLE 23U

#endif
