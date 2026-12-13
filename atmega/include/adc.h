#ifndef ADC_H
#define ADC_H

#include <stdint.h>

/* Inicializa o conversor analogico usando AVcc como referencia. */
void adc_init(void);
/* Le um canal ADC e retorna a conversao em contagens. */
uint16_t adc_ler(uint8_t canal);

#endif
