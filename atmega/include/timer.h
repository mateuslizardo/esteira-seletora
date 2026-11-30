#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define TIMER_TICK_MS 1U
#define PID_PERIODO_MS 50U
#define TELEMETRIA_PERIODO_MS 200U

extern volatile uint8_t flag_pid;
extern volatile uint8_t flag_telemetria;

/* Configura o tick de 1 ms e os periodos das tarefas PID e telemetria. */
void timer_init(void);
/* Retorna o tempo decorrido em milissegundos desde a inicializacao do timer. */
uint32_t timer_millis(void);

#endif
