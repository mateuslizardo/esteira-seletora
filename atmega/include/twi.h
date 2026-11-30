#ifndef TWI_H
#define TWI_H

#include <stdint.h>

#define TWI_OK 0
#define TWI_ERRO 1

/* Inicializa a interface TWI/I2C do microcontrolador. */
void twi_init(void);
/* Escreve um byte no endereco I2C de 7 bits; retorna TWI_OK ou TWI_ERRO. */
uint8_t twi_escrever(uint8_t endereco, uint8_t dado);

#endif
