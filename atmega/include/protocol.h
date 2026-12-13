#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "pid.h"

/* Envia uma linha de telemetria com o estado do PID, RPM e contagens da triagem. */
void protocol_envia(const pid_ctrl_t *pid, float rpm, float setpoint);
/* Processa SET,kp,ki,kd[,setpoint] recebido pela UART. */
void protocol_recebe(pid_ctrl_t *pid, float *setpoint);

#endif
