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

/* Inicializa o controlador e define os ganhos proporcional, integral e derivativo. */
void pid_init(pid_ctrl_t *c, float kp, float ki, float kd);
/* Zera o estado acumulado e os termos calculados do controlador. */
void pid_reset(pid_ctrl_t *c);
/* Substitui os ganhos PID sem alterar o estado acumulado. */
void pid_set_constantes(pid_ctrl_t *c, float kp, float ki, float kd);
/* Atualiza o controlador para a medida e intervalo informados; retorna a saida limitada. */
float pid_atualiza(pid_ctrl_t *c, float setpoint, float medida, float dt);

#endif