#ifndef SORTER_H
#define SORTER_H

#include <stdint.h>

/* Inicializa a entrada do HW-201, o LED de estado e a interrupcao externa. */
void sorter_init(void);
/* Avanca a deteccao de presenca e o acionamento temporizado do servo. */
void sorter_atualiza(void);
/* Retorna o estado atual da saida digital do HW-201 (ativo em nivel baixo). */
uint8_t sorter_sensor_ativo(void);
/* Retorna o total de objetos detectados. */
uint16_t sorter_contar_pecas(void);

#endif
