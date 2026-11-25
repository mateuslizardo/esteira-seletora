#ifndef _PID_H
#define _PID_H

typedef struct pid_ctrl_t pid_ctrl_t;

float pid_atualiza(pid_ctrl_t *c, float setpoint, float medida, float dt);

#endif