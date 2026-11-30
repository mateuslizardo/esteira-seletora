#ifndef SORTER_H
#define SORTER_H

#include <stdint.h>

#define SORTER_LED_BRANCO PB4
#define SORTER_LIMIAR_PADRAO 512U

/* Inicializa a deteccao de pecas, o LED de estado e a interrupcao do sensor. */
void sorter_init(void);
/* Avanca a maquina de estados de leitura, classificacao e acionamento do servo. */
void sorter_atualiza(void);
/* Define o valor minimo do ADC para classificar uma peca como branca. */
void sorter_definir_limiar(uint16_t limiar);
/* Retorna o limiar ADC atualmente usado na classificacao. */
uint16_t sorter_ler_limiar(void);
/* Retorna a quantidade acumulada de pecas classificadas como brancas. */
uint16_t sorter_contar_brancas(void);
/* Retorna a quantidade acumulada de pecas classificadas como pretas. */
uint16_t sorter_contar_pretas(void);

#endif
