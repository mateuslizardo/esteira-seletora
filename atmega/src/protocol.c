#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../include/protocol.h"
#include "../include/uart.h"
#include "../include/sorter.h"

#define PROTOCOL_BUFFER_TAMANHO 48U

static char linha_recebida[PROTOCOL_BUFFER_TAMANHO];
static uint8_t linha_indice = 0;

static void protocol_enviar_float(float valor)
{
    char buffer[12];
    dtostrf(valor, 0, 3, buffer);
    uart_print(buffer);
}

/* Aceita somente um numero completo, finito e nao negativo. */
static uint8_t protocol_parser_float(const char *texto, float *valor)
{
    char *fim;

    *valor = (float)strtod(texto, &fim);
    return fim != texto && *fim == '\0' && isfinite(*valor) && *valor >= 0.0f;
}

void protocol_envia(const pid_ctrl_t *pid, float rpm, float setpoint)
{
    char numero[12];

    /* Formato T: presenca, RPM, setpoint, erro, P, I, D, Kp, Ki, Kd, pecas. */
    uart_print("T,");
    uart_putchar(sorter_sensor_ativo() ? '1' : '0');
    uart_putchar(',');
    protocol_enviar_float(rpm);
    uart_putchar(',');
    protocol_enviar_float(setpoint);
    uart_putchar(',');
    protocol_enviar_float(pid->erro);
    uart_putchar(',');
    protocol_enviar_float(pid->p);
    uart_putchar(',');
    protocol_enviar_float(pid->i);
    uart_putchar(',');
    protocol_enviar_float(pid->d);
    uart_putchar(',');
    protocol_enviar_float(pid->kp);
    uart_putchar(',');
    protocol_enviar_float(pid->ki);
    uart_putchar(',');
    protocol_enviar_float(pid->kd);
    uart_putchar(',');

    itoa(sorter_contar_pecas(), numero, 10);
    uart_print(numero);
    uart_putchar('\n');
}

void protocol_recebe(pid_ctrl_t *pid, float *setpoint)
{
    int16_t caractere;
    char *campos[5];
    char *inicio;
    char *virgula;
    uint8_t campo;
    uint8_t i;
    uint8_t valido;
    float valores[4];

    while ((caractere = uart_getchar()) >= 0) {
        if ((char)caractere == '\n' || (char)caractere == '\r') {
            linha_recebida[linha_indice] = '\0';

            if (linha_indice > 0) {
                inicio = linha_recebida;
                campos[0] = inicio;
                campo = 1;

                while (campo < 5 && (virgula = strchr(inicio, ',')) != NULL) {
                    *virgula = '\0';
                    campos[campo] = virgula + 1;
                    inicio = virgula + 1;
                    campo++;
                }

                /*
                 * Mantem compatibilidade com SET,Kp,Ki,Kd e aceita setpoint opcional.
                 * Um campo corrompido na serial descarta a linha inteira.
                 */
                valido = strcmp(campos[0], "SET") == 0 && campo >= 4;
                for (i = 1; valido && i < campo; i++) {
                    valido = protocol_parser_float(campos[i], &valores[i - 1]);
                }
                if (valido) {
                    pid_set_constantes(pid, valores[0], valores[1], valores[2]);
                    if (campo == 5) {
                        *setpoint = valores[3];
                    }
                }
            }

            linha_indice = 0;
        } else if (linha_indice < (PROTOCOL_BUFFER_TAMANHO - 1U)) {
            linha_recebida[linha_indice] = (char)caractere;
            linha_indice++;
        } else {
            /* Descarta linhas que excedem o buffer; a proxima linha recomeça limpa. */
            linha_indice = 0;
        }
    }
}
