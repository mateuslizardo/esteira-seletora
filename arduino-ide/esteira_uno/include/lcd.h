#ifndef LCD_H
#define LCD_H

#include <stdint.h>

/* Enderecos usuais dos modulos PCF8574 e PCF8574A. */
#define LCD_ENDERECO_I2C 0x27
#define LCD_ENDERECO_I2C_ALTERNATIVO 0x3F

/* Inicializa o LCD I2C em modo de quatro bits. */
void lcd_init(void);
/* Retorna 1 se o LCD responde; se nao, tenta reencontra-lo a cada 2 s. */
uint8_t lcd_verificar(void);
/* Limpa o conteudo exibido no LCD. */
void lcd_limpar(void);
/* Posiciona o cursor na linha (0 ou 1) e coluna informadas. */
void lcd_posicionar(uint8_t linha, uint8_t coluna);
/* Escreve um caractere na posicao atual do cursor. */
void lcd_escrever_caractere(char caractere);
/* Escreve uma string na posicao atual do cursor. */
void lcd_escrever_texto(const char *texto);
/* Formata e escreve um valor float com o numero de casas decimais indicado. */
void lcd_escrever_float(float valor, uint8_t casas);

#endif
