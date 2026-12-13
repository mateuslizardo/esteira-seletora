#ifndef SPEED_SENSOR_H
#define SPEED_SENSOR_H

/* Inicializa a entrada analogica do AS5600. */
void speed_sensor_init(void);
/* Coleta uma amostra angular; deve ser chamada no periodo de amostragem configurado. */
void speed_sensor_amostra(void);
/* Retorna a velocidade media em RPM desde a atualizacao anterior. */
float speed_sensor_atualiza(void);

#endif
