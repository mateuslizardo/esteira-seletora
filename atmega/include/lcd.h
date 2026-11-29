#ifndef LCD_H
#define LCD_H

#include <stdint.h>

#define LCD_ENDERECO_I2C 0x27

void lcd_init(void);
void lcd_limpar(void);
void lcd_posicionar(uint8_t linha, uint8_t coluna);
void lcd_escrever_caractere(char caractere);
void lcd_escrever_texto(const char *texto);
void lcd_escrever_float(float valor, uint8_t casas);

#endif
