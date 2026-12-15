#ifndef ENCODER_H
#define ENCODER_H

#include "pid.h"

/* Configura os sinais do encoder e suas interrupcoes. */
void encoder_init(void);
/*
 * Atualiza o LCD e trata o encoder. Um clique alterna entre escolher e editar
 * os ganhos PID; segurar o botao abre ou fecha a tela do setpoint de RPM.
 */
void encoder_menu(pid_ctrl_t *pid, float *setpoint, float rpm);

#endif
