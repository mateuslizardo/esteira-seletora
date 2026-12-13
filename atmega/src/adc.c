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
