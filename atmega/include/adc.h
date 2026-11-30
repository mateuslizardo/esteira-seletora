#ifndef ADC_H
#define ADC_H

#include <stdint.h>

#define ADC_LDR_CHANNEL 0U
#define ADC_AMOSTRAS 10U

/* Inicializa o conversor analogico usando AVcc como referencia. */
void adc_init(void);
/* Le um canal ADC e retorna a conversao em contagens. */
uint16_t adc_ler(uint8_t canal);
/* Le o LDR e retorna a media das amostras configuradas. */
uint16_t adc_ler_ldr(void);

#endif
