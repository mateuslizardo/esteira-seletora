#include "../include/pid.h"
#include "../include/config.h"

void pid_init(pid_ctrl_t *c, float kp, float ki, float kd)
{
    c->saida_min = CONFIG_PID_SAIDA_MIN;
    c->saida_max = CONFIG_PID_SAIDA_MAX;
    pid_reset(c);
    pid_set_constantes(c, kp, ki, kd);
}

void pid_reset(pid_ctrl_t *c)
{
    c->integral = 0.0f;
    c->medida_ant = 0.0f;
    c->erro = 0.0f;
    c->p = 0.0f;
    c->i = 0.0f;
    c->d = 0.0f;
}

void pid_set_constantes(pid_ctrl_t *c, float kp, float ki, float kd)
{
    c->kp = kp;
    c->ki = ki;
    c->kd = kd;
}

float pid_atualiza(pid_ctrl_t *c, float setpoint, float medida, float dt)
{
    float erro;
    float saida;

    if (dt <= 0.0f) {
        dt = 0.001f;
    }

    erro = setpoint - medida;
    c->erro = erro;

    c->p = c->kp * erro;
    c->integral += erro * dt;
    c->i = c->ki * c->integral;
    /* Derivar a medida evita um salto derivativo quando o setpoint muda. */
    c->d = -c->kd * (medida - c->medida_ant) / dt;
    c->medida_ant = medida;

    saida = c->p + c->i + c->d;

    if (saida > c->saida_max) {
        saida = c->saida_max;
    } else if (saida < c->saida_min) {
        saida = c->saida_min;
    }

    /* Evita acumular integral quando ela empurra a saida contra o limite. */
    if ((saida == c->saida_max && erro > 0.0f) ||
        (saida == c->saida_min && erro < 0.0f)) {
        c->integral -= erro * dt;
        c->i = c->ki * c->integral;
    }

    return saida;
}