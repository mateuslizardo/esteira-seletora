#ifndef UART_LINK_H
#define UART_LINK_H

#include <Arduino.h>

struct Telemetria {
  float ldr;
  float rpm;
  float setpoint;
  float erro;
  float p;
  float i;
  float d;
  float kp;
  float ki;
  float kd;
  uint16_t brancas;
  uint16_t pretas;
};

/* Interpreta uma linha de telemetria T,... e preenche os campos de dados. */
bool uart_parse_telemetria(const String &linha, Telemetria &dados);

#endif
