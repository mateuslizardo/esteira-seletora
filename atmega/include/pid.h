#ifndef PID_H
#define PID_H

typedef struct {
    float kp;
    float ki;
    float kd;
    float integral;
    float medida_ant;
    float erro;
    float p;
    float i;
    float d;
    float saida_min;
    float saida_max;
} pid_ctrl_t;

void pid_init(pid_ctrl_t *c, float kp, float ki, float kd);
void pid_reset(pid_ctrl_t *c);
void pid_set_constantes(pid_ctrl_t *c, float kp, float ki, float kd);
float pid_atualiza(pid_ctrl_t *c, float setpoint, float medida, float dt);

#endif