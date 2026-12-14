/*
 * TESTE - Arduino Uno no lugar do firmware do ATmega.
 *
 * Gera telemetria FALSA (motor e PID simulados) e envia pela serial no mesmo
 * protocolo do projeto:
 *   envia:  T,presenca,rpm,setpoint,erro,P,I,D,Kp,Ki,Kd,pecas
 *   recebe: SET,Kp,Ki,Kd,setpoint
 *
 * Ligacao com o NodeMCU (ESP8266):
 *   D1 (TX) -> divisor 1k/2k -> D5 do NodeMCU
 *   D0 (RX) <- D6 do NodeMCU (direto)
 *   GND     -- GND
 *
 * SOLTE os fios do D0 e do D1 para gravar. Nao precisa de biblioteca.
 * O LED da placa pisca a cada ajuste recebido.
 */

const unsigned long PERIODO_PID_MS = 50;
const unsigned long PERIODO_TELEMETRIA_MS = 200;
const unsigned long PERIODO_PECA_MS = 5000;
const unsigned long DURACAO_PRESENCA_MS = 600;
const unsigned long DURACAO_LED_MS = 300;
const float DT = 0.05f;

/* Ganhos iniciais iguais aos do firmware real; setpoint 0 = motor parado. */
float kp = 1.0f, ki = 0.1f, kd = 0.0f, setpoint = 0.0f;
float rpm = 0.0f, rpmAnterior = 0.0f, integral = 0.0f;
float erro = 0.0f, termoP = 0.0f, termoI = 0.0f, termoD = 0.0f;
unsigned int pecas = 0;

unsigned long ultimoPid = 0, ultimaTelemetria = 0, ultimaPeca = 0, inicioLed = 0;

char linha[48];
byte tamanho = 0;
bool linhaLonga = false;

/* Um passo do PID controlando um motor ficticio de primeira ordem. */
void simularPasso() {
  erro = setpoint - rpm;
  termoP = kp * erro;
  integral += erro * DT;
  termoI = ki * integral;
  termoD = -kd * (rpm - rpmAnterior) / DT;
  rpmAnterior = rpm;

  float saida = termoP + termoI + termoD;
  if (saida > 255.0f) saida = 255.0f;
  if (saida < 0.0f) saida = 0.0f;

  if ((saida >= 255.0f && erro > 0.0f) || (saida <= 0.0f && erro < 0.0f)) {
    integral -= erro * DT;
    termoI = ki * integral;
  }
  rpm += (saida * 200.0f / 255.0f - rpm) * DT / 0.5f;
}

void enviarCampo(float valor) {
  Serial.print(',');
  Serial.print(valor, 3);
}

void enviarTelemetria(bool presenca) {
  /* Ruido de ate 1 RPM, para parecer uma leitura de sensor. */
  float rpmLido = rpm > 1.0f ? rpm + random(-100, 101) / 100.0f : 0.0f;

  Serial.print(F("T,"));
  Serial.print(presenca ? '1' : '0');
  enviarCampo(rpmLido);
  enviarCampo(setpoint);
  enviarCampo(erro);
  enviarCampo(termoP);
  enviarCampo(termoI);
  enviarCampo(termoD);
  enviarCampo(kp);
  enviarCampo(ki);
  enviarCampo(kd);
  Serial.print(',');
  Serial.print(pecas);
  Serial.print('\n');
}

void processarLinha() {
  char *campo = strtok(linha, ",");
  if (campo == NULL || strcmp(campo, "SET") != 0) return;

  float valores[4];
  for (byte i = 0; i < 4; i++) {
    campo = strtok(NULL, ",");
    if (campo == NULL) {
      Serial.print(F("# SET incompleto\n"));
      return;
    }
    valores[i] = atof(campo);
    if (valores[i] < 0.0f) {
      Serial.print(F("# SET com valor negativo\n"));
      return;
    }
  }

  kp = valores[0];
  ki = valores[1];
  kd = valores[2];
  setpoint = valores[3];
  inicioLed = millis();
  digitalWrite(LED_BUILTIN, HIGH);
  /* O ESP ignora linhas com # na telemetria e so as mostra no Monitor Serial. */
  Serial.print(F("# SET aplicado no Uno\n"));
}

void receberSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      linha[tamanho] = '\0';
      if (tamanho > 0 && !linhaLonga) processarLinha();
      tamanho = 0;
      linhaLonga = false;
    } else if (tamanho < sizeof(linha) - 1) {
      linha[tamanho++] = c;
    } else {
      linhaLonga = true;
    }
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  unsigned long agora = millis();

  receberSerial();

  if (agora - ultimoPid >= PERIODO_PID_MS) {
    ultimoPid += PERIODO_PID_MS;
    simularPasso();
  }

  if (rpm <= 5.0f) {
    ultimaPeca = agora;
  } else if (agora - ultimaPeca >= PERIODO_PECA_MS) {
    ultimaPeca = agora;
    pecas++;
  }
  bool presenca = pecas > 0 && rpm > 5.0f && agora - ultimaPeca < DURACAO_PRESENCA_MS;

  if (agora - ultimaTelemetria >= PERIODO_TELEMETRIA_MS) {
    ultimaTelemetria = agora;
    enviarTelemetria(presenca);
  }

  if (digitalRead(LED_BUILTIN) && agora - inicioLed >= DURACAO_LED_MS) {
    digitalWrite(LED_BUILTIN, LOW);
  }
}
