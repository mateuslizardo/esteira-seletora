#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>

#include "../include/encoder.h"
#include "../include/lcd.h"
#include "../include/config.h"
#include "../include/timer.h"

/* Um dos quatro quadros por vez: a tela toda se renova a cada 240 ms. */
#define ENCODER_ATUALIZACAO_LCD_MS 60UL

#define ENCODER_DEBOUNCE_MS 30UL
#define ENCODER_PRESS_LONGO_MS 800UL

#define BOTAO_NADA 0
#define BOTAO_CLIQUE 1
#define BOTAO_LONGO 2

#define ENCODER_A CONFIG_PIN_ENCODER_D6
#define ENCODER_B CONFIG_PIN_ENCODER_D7
#define ENCODER_SW CONFIG_PIN_ENCODER_D8

static volatile int8_t movimento = 0;
static uint8_t estado_anterior = 0;
static uint8_t item_selecionado = 0;
static uint8_t editando = 0;
static uint8_t tela_setpoint = 0;
static uint8_t quadro = 0;

/* Escreve o valor em 5 colunas, reduzindo as casas decimais se for grande. */
static void encoder_exibir_valor(float valor, uint8_t casas)
{
    char texto[12];

    if (valor > 99999.0f) {
        valor = 99999.0f;
    } else if (valor < -9999.0f) {
        valor = -9999.0f;
    }
    /* O sinal negativo ocupa uma coluna. */
    if (valor >= 999.5f || valor <= -99.95f) {
        casas = 0;
    } else if (valor >= 99.95f) {
        casas = 1;
    }
    dtostrf(valor, 5, casas, texto);
    lcd_escrever_texto(texto);
}

static void encoder_exibir_constante(uint8_t item, const char *nome, float valor)
{
    /* '>' marca o item selecionado; '*', o que esta sendo editado. */
    char marca = ' ';

    if (item == item_selecionado) {
        marca = editando ? '*' : '>';
    }
    lcd_escrever_caractere(marca);
    lcd_escrever_texto(nome);
    encoder_exibir_valor(valor, 2);
}

/*
 * Tela de 16x2 em quatro quadros de 8 colunas:
 *   >Kp 5.00 Ki 2.00
 *    Kd 0.00Err -1.5
 * Na tela do setpoint:
 *   Alvo RPM   30.0
 *   RPM real   29.5
 * Escreve um quadro por chamada, para nao segurar o PID durante a tela toda.
 */
static void encoder_exibir_menu(const pid_ctrl_t *pid, float setpoint, float rpm)
{
    if (!lcd_verificar()) {
        return;
    }

    lcd_posicionar(quadro >> 1, (quadro & 1) ? 8 : 0);
    if (tela_setpoint) {
        if (quadro & 1) {
            lcd_escrever_texto("  ");
            encoder_exibir_valor(quadro == 1 ? setpoint : rpm, 1);
            lcd_escrever_caractere(' ');
        } else {
            lcd_escrever_texto(quadro == 0 ? "Alvo RPM" : "RPM real");
        }
    } else if (quadro == 0) {
        encoder_exibir_constante(0, "Kp", pid->kp);
    } else if (quadro == 1) {
        encoder_exibir_constante(1, "Ki", pid->ki);
    } else if (quadro == 2) {
        encoder_exibir_constante(2, "Kd", pid->kd);
    } else {
        lcd_escrever_texto("Err");
        encoder_exibir_valor(pid->erro, 1);
    }
    quadro = (quadro + 1) & 3;
}

void encoder_init(void)
{
    DDRD &= ~((1 << ENCODER_A) | (1 << ENCODER_B));
    PORTD |= (1 << ENCODER_A) | (1 << ENCODER_B);
    DDRB &= ~(1 << ENCODER_SW);
    PORTB |= (1 << ENCODER_SW);

    PCICR |= (1 << PCIE2);
    PCMSK2 |= (1 << PCINT22) | (1 << PCINT23);

    estado_anterior = ((PIND >> ENCODER_A) & 0x01) |
                      (((PIND >> ENCODER_B) & 0x01) << 1);
}

/*
 * Le o botao: clique ao soltar, longo assim que completa o tempo. So aceita um
 * nivel que fique estavel, para ignorar picos de ruido do motor.
 */
static uint8_t encoder_ler_botao(void)
{
    static uint8_t ultima_leitura = 0;
    static uint8_t pressionado = 0;
    static uint8_t longo_avisado = 0;
    static uint32_t inicio = 0;
    uint32_t agora = timer_millis();
    uint8_t leitura = !(PINB & (1 << ENCODER_SW));

    if (leitura != ultima_leitura) {
        ultima_leitura = leitura;
        inicio = agora;
        return BOTAO_NADA;
    }
    if (agora - inicio < ENCODER_DEBOUNCE_MS) {
        return BOTAO_NADA;
    }

    if (leitura != pressionado) {
        pressionado = leitura;
        if (pressionado) {
            longo_avisado = 0;
        } else if (!longo_avisado) {
            return BOTAO_CLIQUE;
        }
    } else if (pressionado && !longo_avisado &&
               agora - inicio >= ENCODER_PRESS_LONGO_MS) {
        longo_avisado = 1;
        return BOTAO_LONGO;
    }
    return BOTAO_NADA;
}

void encoder_menu(pid_ctrl_t *pid, float *setpoint, float rpm)
{
    int8_t passo;
    uint8_t botao;
    static uint32_t ultima_atualizacao = 0;

    /* Copia e zera os eventos da ISR sem perder atualizacoes concorrentes. */
    uint8_t sreg = SREG;
    cli();
    passo = movimento;
    movimento = 0;
    SREG = sreg;
    botao = encoder_ler_botao();

    if (botao == BOTAO_LONGO || (botao == BOTAO_CLIQUE && tela_setpoint)) {
        /* Press longo abre ou fecha a tela do setpoint; um clique tambem fecha. */
        tela_setpoint = !tela_setpoint;
        editando = 0;
        quadro = 0;
    } else if (botao == BOTAO_CLIQUE) {
        /* Um clique alterna entre selecionar o parametro e edita-lo. */
        editando = !editando;
    }

    if (passo != 0) {
        if (tela_setpoint) {
            *setpoint += passo * 1.0f;
            if (*setpoint < 0.0f) *setpoint = 0.0f;
            if (*setpoint > CONFIG_RPM_SETPOINT_MAX) *setpoint = CONFIG_RPM_SETPOINT_MAX;
        } else if (!editando) {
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

    if (timer_millis() - ultima_atualizacao >= ENCODER_ATUALIZACAO_LCD_MS) {
        ultima_atualizacao = timer_millis();
        encoder_exibir_menu(pid, *setpoint, rpm);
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
