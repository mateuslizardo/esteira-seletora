#ifndef TWI_H
#define TWI_H

#include <stdint.h>

#define TWI_OK 0
#define TWI_ERRO 1

void twi_init(void);
uint8_t twi_escrever(uint8_t endereco, uint8_t dado);

#endif
