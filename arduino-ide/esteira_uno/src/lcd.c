#include <avr/io.h>
#include <stdlib.h>
#include <util/delay.h>

#include "../include/lcd.h"
#include "../include/twi.h"
#include "../include/timer.h"

#define LCD_RS (1 << 0)
#define LCD_ENABLE (1 << 2)
#define LCD_BACKLIGHT (1 << 3)
#define LCD_NOVA_TENTATIVA_MS 2000UL

/* Sem LCD, as escritas sao ignoradas e o restante do sistema segue rodando. */
static uint8_t lcd_presente = 0;
static uint8_t lcd_endereco = LCD_ENDERECO_I2C;
static uint32_t lcd_ultima_tentativa = 0;

/* Testa os dois enderecos usuais e guarda o que responder. */
static uint8_t lcd_procurar(void)
{
    lcd_endereco = LCD_ENDERECO_I2C;
    if (twi_escrever(lcd_endereco, LCD_BACKLIGHT) == TWI_OK) {
        return 1;
    }
    lcd_endereco = LCD_ENDERECO_I2C_ALTERNATIVO;
    return twi_escrever(lcd_endereco, LCD_BACKLIGHT) == TWI_OK;
}

static void lcd_enviar(uint8_t dados)
{
    if (!lcd_presente) {
        return;
    }

    /* Uma falha pode deixar o LCD fora de sincronia no modo de 4 bits. */
    if (twi_escrever(lcd_endereco, dados) != TWI_OK) {
        lcd_presente = 0;
    }
}

static void lcd_pulso_enable(uint8_t dados)
{
    if (!lcd_presente) {
        return;
    }

    lcd_enviar(dados | LCD_ENABLE | LCD_BACKLIGHT);
    _delay_us(1);
    lcd_enviar((dados & ~LCD_ENABLE) | LCD_BACKLIGHT);
    _delay_us(50);
}

static void lcd_escrever_nibble(uint8_t nibble, uint8_t rs)
{
    /* O expansor I2C envia os dados ao LCD em duas metades de 4 bits. */
    uint8_t dados = (nibble << 4) & 0xF0;
    if (rs) {
        dados |= LCD_RS;
    }
    lcd_pulso_enable(dados);
}

static void lcd_comando(uint8_t comando)
{
    lcd_escrever_nibble(comando >> 4, 0);
    lcd_escrever_nibble(comando & 0x0F, 0);
}

void lcd_init(void)
{
    twi_init();
    _delay_ms(50);

    lcd_presente = 0;
    if (!lcd_procurar()) {
        return;
    }
    lcd_presente = 1;

    lcd_escrever_nibble(0x03, 0);
    _delay_ms(5);
    lcd_escrever_nibble(0x03, 0);
    _delay_us(150);
    lcd_escrever_nibble(0x03, 0);
    lcd_escrever_nibble(0x02, 0);

    lcd_comando(0x28);
    lcd_comando(0x0C);
    lcd_comando(0x06);
    lcd_limpar();
}

uint8_t lcd_verificar(void)
{
    /* Procura o LCD de tempos em tempos, caso ele seja conectado depois. */
    if (!lcd_presente &&
        timer_millis() - lcd_ultima_tentativa >= LCD_NOVA_TENTATIVA_MS) {
        lcd_ultima_tentativa = timer_millis();
        twi_init();
        if (lcd_procurar()) {
            lcd_init();
        }
    }
    return lcd_presente;
}

void lcd_limpar(void)
{
    if (!lcd_presente) {
        return;
    }

    lcd_comando(0x01);
    _delay_ms(2);
}

void lcd_posicionar(uint8_t linha, uint8_t coluna)
{
    const uint8_t endereco[] = {0x00, 0x40};
    if (linha > 1) {
        linha = 1;
    }
    lcd_comando(0x80 | (endereco[linha] + coluna));
}

void lcd_escrever_caractere(char caractere)
{
    lcd_escrever_nibble((uint8_t)caractere >> 4, 1);
    lcd_escrever_nibble((uint8_t)caractere & 0x0F, 1);
}

void lcd_escrever_texto(const char *texto)
{
    while (*texto != '\0') {
        lcd_escrever_caractere(*texto);
        texto++;
    }
}

void lcd_escrever_float(float valor, uint8_t casas)
{
    char buffer[12];
    dtostrf(valor, 0, casas, buffer);
    lcd_escrever_texto(buffer);
}
