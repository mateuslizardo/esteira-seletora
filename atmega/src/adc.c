#include <avr/io.h>

#include "../include/adc.h"

void adc_init(void)
{
    /* Usa AVcc como referencia e prescaler 128 para o ADC. */
    ADMUX = (1 << REFS0);
    ADCSRA = (1 << ADEN);
    ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

uint16_t adc_ler(uint8_t canal)
{
    uint8_t canal_atual;

    canal_atual = canal & 0x0F;

    ADMUX = (ADMUX & 0xF0) | canal_atual;
    ADCSRA |= (1 << ADSC);

    while (ADCSRA & (1 << ADSC)) {
    }

    return ADC;
}

uint16_t adc_ler_ldr(void)
{
    uint32_t soma = 0;
    uint8_t i;

    /* A media de varias leituras reduz ruido na classificacao das pecas. */
    for (i = 0; i < ADC_AMOSTRAS; i++) {
        soma += adc_ler(ADC_LDR_CHANNEL);
    }

    return (uint16_t)(soma / ADC_AMOSTRAS);
}
