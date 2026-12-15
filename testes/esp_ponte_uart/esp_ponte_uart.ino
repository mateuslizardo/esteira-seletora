/*
 * TESTE - NodeMCU (ESP8266) como ponte entre o Arduino Uno e o painel.
 *
 * Nao inventa nenhum dado: le a telemetria que chega do Uno pela serial,
 * publica no MQTT e devolve ao Uno os ajustes feitos no painel. Faz o mesmo que
 * o firmware principal, mas mostra no Monitor Serial onde a comunicacao falha.
 *
 * Ligacao com o Uno:
 *   D5 (RX) <- divisor 1k/2k <- D1 (TX) do Uno
 *   D6 (TX) -> D0 (RX) do Uno (direto)
 *   GND     -- GND
 *
 * Bibliotecas: PubSubClient 2.8+ e ArduinoJson 6. Monitor Serial: 115200 baud.
 */
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <SoftwareSerial.h>

/* ===== Configuracao ===== */
#define WIFI_SSID "Gabriel’s iPhone" /* apostrofo curvo, como no iPhone */
#define WIFI_SENHA "gabrielg"

#define MQTT_HOST "35.255.119.31"
#define MQTT_PORT 1883
#define MQTT_USUARIO "esteira"
#define MQTT_SENHA "esteira"
#define MQTT_CLIENT_ID "esteira-esp-ponte"

#define MQTT_TOPICO_TELEMETRIA "esteira/telemetria"
#define MQTT_TOPICO_AJUSTE "esteira/ajuste"

#define UART_RX_PIN 14 /* D5 */
#define UART_TX_PIN 12 /* D6 */
#define UART_BAUD 9600
/* ======================== */

const int TOTAL_CAMPOS = 11;
const char *const NOMES[TOTAL_CAMPOS] = {"presenca", "rpm", "setpoint", "erro", "p", "i",
                                         "d", "kp", "ki", "kd", "pecas"};
const unsigned long PERIODO_RESUMO_MS = 2000;
const unsigned long PERIODO_RECONEXAO_MS = 3000;
const unsigned long PERIODO_REENVIO_MS = 400;
const unsigned long SILENCIO_UNO_MS = 1000;
const int MAX_ENVIOS = 25;

SoftwareSerial unoSerial(UART_RX_PIN, UART_TX_PIN);
WiFiClient wifiCliente;
PubSubClient mqtt(wifiCliente);

char linha[128];
size_t tamanho = 0;
bool linhaLonga = false;

float valores[TOTAL_CAMPOS];
bool temTelemetria = false;
unsigned long validas = 0, invalidas = 0, publicadas = 0;
unsigned long ultimoResumo = 0, ultimaReconexao = 0;

void conectarWiFi() {
  Serial.printf("\nConectando ao Wi-Fi \"%s\"", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);

  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
    if (millis() - inicio > 20000) {
      Serial.printf("\nSem conexao (status=%d). Confira o hotspot.\n", (int)WiFi.status());
      inicio = millis();
    }
  }
  Serial.print("\nWi-Fi conectado, IP ");
  Serial.println(WiFi.localIP());
}

void conectarMqtt() {
  Serial.printf("Conectando ao MQTT %s:%d... ", MQTT_HOST, MQTT_PORT);
  if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USUARIO, MQTT_SENHA)) {
    mqtt.subscribe(MQTT_TOPICO_AJUSTE, 1);
    Serial.println("conectado");
  } else {
    Serial.printf("falhou, rc=%d\n", mqtt.state());
  }
}

/*
 * O ajuste e repetido ate a telemetria mostrar que o Uno o aplicou. O envio
 * ocorre logo depois de uma linha do Uno, no intervalo em que ele esta calado:
 * a SoftwareSerial corrompe os bytes quando envia e recebe ao mesmo tempo.
 */
float alvo[4]; /* kp, ki, kd, setpoint */
bool ajustePendente = false;
int envios = 0;
unsigned long ultimoEnvio = 0, ultimaLinhaUno = 0;

void enviarAjuste() {
  if (envios >= MAX_ENVIOS) {
    ajustePendente = false;
    Serial.println(">>> O Uno NAO confirmou o ajuste: confira o fio D6 -> D0 do Uno");
    return;
  }
  char comando[64];
  snprintf(comando, sizeof(comando), "SET,%.3f,%.3f,%.3f,%.3f",
           alvo[0], alvo[1], alvo[2], alvo[3]);
  /* O '\n' inicial separa o comando de qualquer ruido anterior. */
  unoSerial.print('\n');
  unoSerial.print(comando);
  unoSerial.print('\n');
  envios++;
  ultimoEnvio = millis();
  Serial.printf(">>> Painel -> Uno: %s (envio %d)\n", comando, envios);
}

void conferirAjuste() {
  const int campos[4] = {7, 8, 9, 2}; /* posicoes de kp, ki, kd, setpoint em NOMES */
  for (int i = 0; i < 4; i++) {
    if (fabsf(valores[campos[i]] - alvo[i]) > 0.002f + alvo[i] * 1e-5f) return;
  }
  ajustePendente = false;
  Serial.printf(">>> Ajuste confirmado pelo Uno apos %d envio(s)\n", envios);
}

/* Painel -> Uno */
void aoReceberMqtt(char *topico, byte *dados, unsigned int total) {
  StaticJsonDocument<256> ajuste;
  if (deserializeJson(ajuste, dados, total)) {
    Serial.println("Ajuste invalido recebido do painel");
    return;
  }
  if (!ajuste["kp"].is<float>() || !ajuste["ki"].is<float>() ||
      !ajuste["kd"].is<float>() || !ajuste["setpoint"].is<float>()) {
    Serial.println("Ajuste incompleto recebido do painel");
    return;
  }

  alvo[0] = ajuste["kp"].as<float>();
  alvo[1] = ajuste["ki"].as<float>();
  alvo[2] = ajuste["kd"].as<float>();
  alvo[3] = ajuste["setpoint"].as<float>();
  ajustePendente = true;
  envios = 0;
  ultimoEnvio = millis() - PERIODO_REENVIO_MS; /* envia na proxima linha do Uno */
}

/* Exige exatamente os 11 campos numericos depois de "T,". */
bool interpretarTelemetria(const char *texto) {
  float lidos[TOTAL_CAMPOS];
  const char *p = texto + 2;
  for (int i = 0; i < TOTAL_CAMPOS; i++) {
    char *fim;
    lidos[i] = strtod(p, &fim);
    if (fim == p) return false;
    if (*fim != (i < TOTAL_CAMPOS - 1 ? ',' : '\0')) return false;
    p = fim + 1;
  }
  memcpy(valores, lidos, sizeof(valores));
  return true;
}

/* Uno -> painel */
void publicarTelemetria() {
  char json[256];
  size_t n = snprintf(json, sizeof(json), "{");
  for (int i = 0; i < TOTAL_CAMPOS && n < sizeof(json); i++) {
    bool inteiro = (i == 0 || i == TOTAL_CAMPOS - 1);
    n += snprintf(json + n, sizeof(json) - n, "%s\"%s\":%.*f",
                  i ? "," : "", NOMES[i], inteiro ? 0 : 3, valores[i]);
  }
  if (n < sizeof(json)) n += snprintf(json + n, sizeof(json) - n, "}");
  if (n < sizeof(json) && mqtt.publish(MQTT_TOPICO_TELEMETRIA, json)) publicadas++;
}

void processarLinha() {
  if (linha[0] == '#') {
    Serial.printf("<<< Uno: %s\n", linha);
  } else if (strncmp(linha, "T,", 2) == 0 && interpretarTelemetria(linha)) {
    validas++;
    temTelemetria = true;
    if (ajustePendente && envios > 0) conferirAjuste();
    if (mqtt.connected()) publicarTelemetria();
  } else {
    invalidas++;
    Serial.printf("Linha invalida do Uno: %s\n", linha);
  }
  ultimaLinhaUno = millis();
  if (ajustePendente && millis() - ultimoEnvio >= PERIODO_REENVIO_MS) enviarAjuste();
}

void receberUno() {
  while (unoSerial.available()) {
    char c = unoSerial.read();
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

void mostrarResumo() {
  if (validas == 0 && invalidas == 0) {
    Serial.println("NADA recebido do Uno: confira D1->divisor->D5, o GND em comum e se o Uno esta ligado");
  } else if (temTelemetria) {
    Serial.printf("Uno: %lu ok, %lu invalidas | publicadas: %lu | rpm=%.1f setpoint=%.1f kp=%.3f ki=%.3f kd=%.3f\n",
                  validas, invalidas, publicadas, valores[1], valores[2],
                  valores[7], valores[8], valores[9]);
  }
  validas = invalidas = publicadas = 0;
}

void setup() {
  Serial.begin(115200);
  unoSerial.begin(UART_BAUD);
  delay(200);
  Serial.println("\n\n=== Teste da ponte: Uno -> ESP -> painel ===");
  conectarWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(aoReceberMqtt);
  mqtt.setBufferSize(512);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) conectarWiFi();

  receberUno();

  unsigned long agora = millis();
  if (mqtt.connected()) {
    mqtt.loop();
  } else if (ultimaReconexao == 0 || agora - ultimaReconexao >= PERIODO_RECONEXAO_MS) {
    ultimaReconexao = agora;
    conectarMqtt();
  }

  /* Sem telemetria chegando, envia assim mesmo. */
  if (ajustePendente && agora - ultimaLinhaUno >= SILENCIO_UNO_MS &&
      agora - ultimoEnvio >= SILENCIO_UNO_MS) {
    enviarAjuste();
  }

  if (agora - ultimoResumo >= PERIODO_RESUMO_MS) {
    ultimoResumo = agora;
    mostrarResumo();
  }
}
