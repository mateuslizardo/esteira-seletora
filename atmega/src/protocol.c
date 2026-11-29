#include <stdlib.h>
#include <string.h>

#include "../include/protocol.h"
#include "../include/uart.h"
#include "../include/adc.h"
#include "../include/sorter.h"

#define PROTOCOL_BUFFER_TAMANHO 32U

static char linha_recebida[PROTOCOL_BUFFER_TAMANHO];
static uint8_t linha_indice = 0;

static void protocol_enviar_float(float valor)
{
    char buffer[12];
    dtostrf(valor, 0, 3, buffer);
    uart_print(buffer);
}

static float protocol_parser_float(const char *texto)
{
    char *fim;
    float valor;

    valor = strtof(texto, &fim);
    if (fim == texto) {
        return 0.0f;
    }

    return valor;
}

void protocol_envia(const pid_ctrl_t *pid, float rpm, float setpoint)
{
    char numero[12];

    /* Formato T: LDR, RPM, setpoint, erro, P, I, D, Kp, Ki, Kd, brancas, pretas. */
    uart_print("T,");
    protocol_enviar_float((float)adc_ler_ldr());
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

    itoa(sorter_contar_brancas(), numero, 10);
    uart_print(numero);
    uart_putchar(',');

    itoa(sorter_contar_pretas(), numero, 10);
    uart_print(numero);
    uart_putchar('\n');
}

void protocol_recebe(pid_ctrl_t *pid)
{
    int16_t caractere;
    char *campos[4];
    char *inicio;
    char *virgula;
    uint8_t campo;

    while ((caractere = uart_getchar()) >= 0) {
        if ((char)caractere == '\n' || (char)caractere == '\r') {
            linha_recebida[linha_indice] = '\0';

            if (linha_indice > 0) {
                inicio = linha_recebida;
                campos[0] = inicio;
                campo = 1;

                while (campo < 4 && (virgula = strchr(inicio, ',')) != NULL) {
                    *virgula = '\0';
                    campos[campo] = virgula + 1;
                    inicio = virgula + 1;
                    campo++;
                }

                /* Comando de ajuste recebido: SET,Kp,Ki,Kd. */
                if (strcmp(campos[0], "SET") == 0 && campo == 4) {
                    pid_set_constantes(
                        pid,
                        protocol_parser_float(campos[1]),
                        protocol_parser_float(campos[2]),
                        protocol_parser_float(campos[3])
                    );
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
