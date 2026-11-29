#include <avr/io.h>

#include "../include/twi.h"

void twi_init(void)
{
    TWSR = 0;
    TWBR = 72;
    TWCR = (1 << TWEN);
}

uint8_t twi_escrever(uint8_t endereco, uint8_t dado)
{
    /* Envia START, endereco com bit de escrita e um byte ao dispositivo I2C. */
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT))) {
    }
    if ((TWSR & 0xF8) != 0x08) {
        return TWI_ERRO;
    }

    TWDR = (uint8_t)(endereco << 1);
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT))) {
    }
    if ((TWSR & 0xF8) != 0x18) {
        TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
        return TWI_ERRO;
    }

    TWDR = dado;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT))) {
    }
    if ((TWSR & 0xF8) != 0x28) {
        TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
        return TWI_ERRO;
    }

    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
    return TWI_OK;
}
