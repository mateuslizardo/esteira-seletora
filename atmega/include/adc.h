#ifndef ADC_H
#define ADC_H

#include <stdint.h>

#define ADC_LDR_CHANNEL 0U
#define ADC_AMOSTRAS 10U

void adc_init(void);
uint16_t adc_ler(uint8_t canal);
uint16_t adc_ler_ldr(void);

#endif
