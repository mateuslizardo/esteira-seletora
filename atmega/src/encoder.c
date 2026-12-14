#include <avr/io.h>
#include <avr/interrupt.h>

#include "../include/encoder.h"
#include "../include/lcd.h"
#include "../include/config.h"
#include "../include/timer.h"

#define ENCODER_ATUALIZACAO_LCD_MS 250UL

#define ENCODER_A CONFIG_PIN_ENCODER_D6
#define ENCODER_B CONFIG_PIN_ENCODER_D7
#define ENCODER_SW CONFIG_PIN_ENCODER_D8

static volatile int8_t movimento = 0;
static volatile uint8_t botao_pressionado = 0;
static uint8_t estado_anterior = 0;
static uint8_t item_selecionado = 0;
static uint8_t editando = 0;

static void encoder_exibir_menu(pid_ctrl_t *pid)
{
    lcd_limpar();
    lcd_posicionar(0, 0);

    if (item_selecionado == 0) {
        lcd_escrever_texto(editando ? ">Kp " : " Kp ");
        lcd_escrever_float(pid->kp, 3);
    } else if (item_selecionado == 1) {
        lcd_escrever_texto(editando ? ">Ki " : " Ki ");
        lcd_escrever_float(pid->ki, 3);
    } else {
        lcd_escrever_texto(editando ? ">Kd " : " Kd ");
        lcd_escrever_float(pid->kd, 3);
    }

    lcd_posicionar(1, 0);
    lcd_escrever_texto("Erro:");
    lcd_escrever_float(pid->erro, 2);
}

void encoder_init(void)
{
    DDRD &= ~((1 << ENCODER_A) | (1 << ENCODER_B));
    PORTD |= (1 << ENCODER_A) | (1 << ENCODER_B);
    DDRB &= ~(1 << ENCODER_SW);
    PORTB |= (1 << ENCODER_SW);

    PCICR |= (1 << PCIE2);
    PCMSK2 |= (1 << PCINT22) | (1 << PCINT23);
    PCICR |= (1 << PCIE0);
    PCMSK0 |= (1 << PCINT0);

    estado_anterior = ((PIND >> ENCODER_A) & 0x01) |
                      (((PIND >> ENCODER_B) & 0x01) << 1);
}

void encoder_menu(pid_ctrl_t *pid)
{
    int8_t passo;
    uint8_t botao;
    static uint8_t botao_anterior = 0;
    static uint32_t ultima_atualizacao = 0;

    /* Copia e zera os eventos da ISR sem perder atualizacoes concorrentes. */
    uint8_t sreg = SREG;
    cli();
    passo = movimento;
    movimento = 0;
    botao = botao_pressionado;
    botao_pressionado = 0;
    SREG = sreg;

    if (botao && !botao_anterior) {
        /* Um clique alterna entre selecionar o parametro e edita-lo. */
        editando = !editando;
    }
    botao_anterior = botao;

    if (passo != 0) {
        if (!editando) {
            item_selecionado += passo;
            if (item_selecionado > 2) {
                item_selecionado = passo < 0 ? 0 : 2;
            }
        } else if (item_selecionado == 0) {
            pid->kp += passo * 0.100f;
            if (pid->kp < 0.0f) pid->kp = 0.0f;
        } else if (item_selecionado == 1) {
            pid->ki += passo * 0.010f;
            if (pid->ki < 0.0f) pid->ki = 0.0f;
        } else {
            pid->kd += passo * 0.010f;
            if (pid->kd < 0.0f) pid->kd = 0.0f;
        }
    }

    if (timer_millis() - ultima_atualizacao >= ENCODER_ATUALIZACAO_LCD_MS ||
        passo != 0 || botao) {
        ultima_atualizacao = timer_millis();
        encoder_exibir_menu(pid);
    }
}

ISR(PCINT2_vect)
{
    uint8_t estado = ((PIND >> ENCODER_A) & 0x01) |
                     (((PIND >> ENCODER_B) & 0x01) << 1);

    /* Decodifica a sequencia Gray do encoder para obter o sentido do giro. */
    if (estado != estado_anterior) {
        if ((estado_anterior == 0 && estado == 1) ||
            (estado_anterior == 1 && estado == 3) ||
            (estado_anterior == 3 && estado == 2) ||
            (estado_anterior == 2 && estado == 0)) {
            movimento++;
        } else {
            movimento--;
        }
        estado_anterior = estado;
    }
}

ISR(PCINT0_vect)
{
    if (!(PINB & (1 << ENCODER_SW))) {
        botao_pressionado = 1;
    }
}
