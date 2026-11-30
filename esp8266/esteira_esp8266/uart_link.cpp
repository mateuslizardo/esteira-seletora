#include "uart_link.h"

bool uart_parse_telemetria(const String &linha, Telemetria &dados) {
  // A linha serial usa T seguido por doze campos separados por virgula.
  if (!linha.startsWith("T,")) {
    return false;
  }

  String campos[12];
  int inicio = 2;

  for (int i = 0; i < 12; i++) {
    int fim = linha.indexOf(',', inicio);
    if (fim < 0) {
      fim = linha.length();
    }
    campos[i] = linha.substring(inicio, fim);
    inicio = fim + 1;
  }

  dados.ldr = campos[0].toFloat();
  dados.rpm = campos[1].toFloat();
  dados.setpoint = campos[2].toFloat();
  dados.erro = campos[3].toFloat();
  dados.p = campos[4].toFloat();
  dados.i = campos[5].toFloat();
  dados.d = campos[6].toFloat();
  dados.kp = campos[7].toFloat();
  dados.ki = campos[8].toFloat();
  dados.kd = campos[9].toFloat();
  dados.brancas = (uint16_t)campos[10].toInt();
  dados.pretas = (uint16_t)campos[11].toInt();

  return true;
}
