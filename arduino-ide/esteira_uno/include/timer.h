#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include "config.h"

#define TIMER_TICK_MS CONFIG_TIMER_TICK_MS
#define SPEED_SAMPLE_MS CONFIG_SPEED_SAMPLE_MS
#define PID_PERIODO_MS CONFIG_PID_PERIODO_MS
#define TELEMETRIA_PERIODO_MS CONFIG_TELEMETRIA_PERIODO_MS

extern volatile uint8_t flag_speed_sample;
extern volatile uint8_t flag_pid;
extern volatile uint8_t flag_telemetria;

/* Configura o tick de 1 ms e os periodos das tarefas PID e telemetria. */
void timer_init(void);
/* Retorna o tempo decorrido em milissegundos desde a inicializacao do timer. */
uint32_t timer_millis(void);

#endif
