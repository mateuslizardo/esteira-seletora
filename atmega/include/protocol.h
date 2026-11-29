#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "pid.h"

void protocol_envia(const pid_ctrl_t *pid, float rpm, float setpoint);
void protocol_recebe(pid_ctrl_t *pid);

#endif
