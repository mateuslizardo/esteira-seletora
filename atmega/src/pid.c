#include "include/pid.h"

typedef struct {
    float kp, ki, kd;
    float integral, medida_ant, erro;
    float p, i, d;                 /* termos separados, enviados à GUI */
    float saida_min, saida_max;
} pid_ctrl_t;

float pid_atualiza(pid_ctrl_t *c, float setpoint, float medida, float dt)
{
    float erro = setpoint - medida;
    c->erro = erro;
    c->p = c->kp * erro;
    c->integral += erro * dt;
    c->i = c->ki * c->integral;
    c->d = -c->kd * (medida - c->medida_ant) / dt;   /* derivada sobre a medição */
    c->medida_ant = medida;

    float saida = c->p + c->i + c->d;
    if (saida > c->saida_max) { saida = c->saida_max; c->integral -= erro * dt; }
    if (saida < c->saida_min) { saida = c->saida_min; c->integral -= erro * dt; }
    return saida;
}