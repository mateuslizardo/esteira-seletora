#include <avr/io.h>
#include <stdint.h>

#include "../include/adc.h"
#include "../include/config.h"
#include "../include/speed_sensor.h"
#include "../include/timer.h"

#define AS5600_RESOLUCAO 4096L
#define AS5600_MEIA_VOLTA (AS5600_RESOLUCAO / 2L)

static uint16_t posicao_anterior;
static uint32_t tempo_inicio_intervalo;
static int32_t deslocamento_acumulado;
static float rpm_atual;

static uint16_t speed_sensor_posicao(void)
{
    uint16_t leitura = adc_ler(CONFIG_PIN_AS5600_A1);
    uint32_t posicao;

    if (leitura <= CONFIG_AS5600_ADC_MIN) {
        return 0;
    }
    if (leitura >= CONFIG_AS5600_ADC_MAX) {
        return (uint16_t)(AS5600_RESOLUCAO - 1L);
    }

    posicao = ((uint32_t)(leitura - CONFIG_AS5600_ADC_MIN) *
               AS5600_RESOLUCAO) /
              (CONFIG_AS5600_ADC_MAX - CONFIG_AS5600_ADC_MIN);
    return (uint16_t)posicao;
}

void speed_sensor_init(void)
{
    DDRC &= ~(1 << PC1);
    DIDR0 |= (1 << ADC1D);
    posicao_anterior = speed_sensor_posicao();
    tempo_inicio_intervalo = timer_millis();
    deslocamento_acumulado = 0;
    rpm_atual = 0.0f;
}

void speed_sensor_amostra(void)
{
    uint16_t posicao = speed_sensor_posicao();
    int16_t delta;

    delta = (int16_t)posicao - (int16_t)posicao_anterior;
    if (delta > AS5600_MEIA_VOLTA) {
        delta -= AS5600_RESOLUCAO;
    } else if (delta < -AS5600_MEIA_VOLTA) {
        delta += AS5600_RESOLUCAO;
    }

    deslocamento_acumulado += delta;
    posicao_anterior = posicao;
}

float speed_sensor_atualiza(void)
{
    uint32_t tempo = timer_millis();
    uint32_t intervalo;
    int32_t deslocamento = deslocamento_acumulado;

    intervalo = tempo - tempo_inicio_intervalo;
    if (intervalo == 0U) {
        return rpm_atual;
    }

    if (deslocamento < 0) {
        deslocamento = -deslocamento;
    }

    rpm_atual = ((float)deslocamento * 60000.0f) /
                ((float)AS5600_RESOLUCAO * (float)intervalo *
                 CONFIG_AS5600_REDUCAO);

    deslocamento_acumulado = 0;
    tempo_inicio_intervalo = tempo;
    return rpm_atual;
}
