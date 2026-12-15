#include <avr/io.h>

#include "../include/twi.h"

/* Cerca de 1 ms a 16 MHz; um byte a 100 kHz leva menos de 0,1 ms. */
#define TWI_TIMEOUT_CICLOS 2000U

/* Espera o fim da operacao sem travar se o barramento nao responder. */
static uint8_t twi_aguardar(void)
{
    uint16_t restante = TWI_TIMEOUT_CICLOS;

    while (!(TWCR & (1 << TWINT))) {
        if (--restante == 0) {
            TWCR = 0; /* Solta o barramento; a proxima escrita o reativa. */
            return TWI_ERRO;
        }
    }
    return TWI_OK;
}

void twi_init(void)
{
    /* Pull-ups internos em SDA e SCL, caso faltem no modulo do LCD. */
    DDRC &= ~((1 << PC4) | (1 << PC5));
    PORTC |= (1 << PC4) | (1 << PC5);

    TWSR = 0;
    TWBR = 72;
    TWCR = (1 << TWEN);
}

uint8_t twi_escrever(uint8_t endereco, uint8_t dado)
{
    uint16_t restante = TWI_TIMEOUT_CICLOS;

    /* Um START antes do fim do STOP anterior faria a escrita falhar. */
    while ((TWCR & (1 << TWSTO)) && --restante) {
    }

    /* Envia START, endereco com bit de escrita e um byte ao dispositivo I2C. */
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    if (twi_aguardar() != TWI_OK) {
        return TWI_ERRO;
    }
    if ((TWSR & 0xF8) != 0x08) {
        return TWI_ERRO;
    }

    TWDR = (uint8_t)(endereco << 1);
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (twi_aguardar() != TWI_OK) {
        return TWI_ERRO;
    }
    if ((TWSR & 0xF8) != 0x18) {
        TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
        return TWI_ERRO;
    }

    TWDR = dado;
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (twi_aguardar() != TWI_OK) {
        return TWI_ERRO;
    }
    if ((TWSR & 0xF8) != 0x28) {
        TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
        return TWI_ERRO;
    }

    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
    return TWI_OK;
}
