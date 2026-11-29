#ifndef SORTER_H
#define SORTER_H

#include <stdint.h>

#define SORTER_LED_BRANCO PB4
#define SORTER_LIMIAR_PADRAO 512U

void sorter_init(void);
void sorter_atualiza(void);
void sorter_definir_limiar(uint16_t limiar);
uint16_t sorter_ler_limiar(void);
uint16_t sorter_contar_brancas(void);
uint16_t sorter_contar_pretas(void);

#endif
