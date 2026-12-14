/*
 * Teste do ESP sem o ATmega: publica telemetria FALSA no broker MQTT e reage
 * aos ajustes enviados pelo painel, simulando o motor e o PID.
 *
 * Antes de gravar: preencha o Wi-Fi abaixo e desative a aba "Simulador ESP"
 * no Node-RED, senao os dois publicam no mesmo topico.
 *
 * Bibliotecas: PubSubClient 2.8+ e ArduinoJson 6. Monitor Serial: 115200 baud.
 * Escrito para ESP8266 e ESP32.
 */
#if defined(ESP32)
#include <WiFi.h>
#else
#include <ESP8266WiFi.h>
#endif
#include <PubSubClient.h>
#include <ArduinoJson.h>

/* ===== Configuracao ===== */
/* Rede de 2,4 GHz com nome e senha comuns (eduroam nao funciona). */
#define WIFI_SSID "Gabriel’s iPhone" /* apostrofo curvo, como no iPhone */
#define WIFI_SENHA "gabrielg"

#define MQTT_HOST "35.255.119.31"
#define MQTT_PORT 1883
#define MQTT_USUARIO "esteira"
#define MQTT_SENHA "esteira"
#define MQTT_CLIENT_ID "esteira-esp-teste"

#define MQTT_TOPICO_TELEMETRIA "esteira/telemetria"
#define MQTT_TOPICO_AJUSTE "esteira/ajuste"
/* ======================== */

const unsigned long PERIODO_TELEMETRIA_MS = 200;
const unsigned long PERIODO_LOG_MS = 2000;
const unsigned long PERIODO_RECONEXAO_MS = 3000;
const unsigned long PERIODO_PECA_MS = 5000;
const float DT = 0.05f; /* mesmo periodo do PID no ATmega */

WiFiClient wifiCliente;
PubSubClient mqtt(wifiCliente);

/* Ganhos iniciais iguais aos do firmware do ATmega. */
float kp = 1.0f, ki = 0.1f, kd = 0.0f, setpoint = 0.0f;
float rpm = 0.0f, rpmAnterior = 0.0f, integral = 0.0f;
float erro = 0.0f, termoP = 0.0f, termoI = 0.0f, termoD = 0.0f;
int presenca = 0;
unsigned int pecas = 0;

unsigned long ultimaTelemetria = 0;
unsigned long ultimoLog = 0;
unsigned long ultimaReconexao = 0;
unsigned long ultimaPeca = 0;

void conectarWiFi() {
  Serial.printf("\nConectando ao Wi-Fi \"%s\"", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);

  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
    if (millis() - inicio > 20000) {
      Serial.printf("\nSem conexao (status=%d). Confira nome, senha e se a rede e 2,4 GHz.\n",
                    (int)WiFi.status());
      inicio = millis();
    }
  }
  Serial.print("\nWi-Fi conectado, IP ");
  Serial.println(WiFi.localIP());
}

void aoReceberMqtt(char *topico, byte *dados, unsigned int tamanho) {
  StaticJsonDocument<256> ajuste;
  if (deserializeJson(ajuste, dados, tamanho)) {
    Serial.println("Ajuste invalido recebido");
    return;
  }

  kp = ajuste["kp"] | kp;
  ki = ajuste["ki"] | ki;
  kd = ajuste["kd"] | kd;
  setpoint = ajuste["setpoint"] | setpoint;
  Serial.printf(">>> Ajuste do painel: kp=%.3f ki=%.3f kd=%.3f setpoint=%.1f\n",
                kp, ki, kd, setpoint);
}

void conectarMqtt() {
  Serial.printf("Conectando ao MQTT %s:%d... ", MQTT_HOST, MQTT_PORT);
  if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USUARIO, MQTT_SENHA)) {
    mqtt.subscribe(MQTT_TOPICO_AJUSTE, 1);
    Serial.println("conectado");
  } else {
    /* rc=-2: broker inacessivel; rc=5: usuario ou senha recusados. */
    Serial.printf("falhou, rc=%d\n", mqtt.state());
  }
}

/* Um passo de 50 ms do PID, controlando um motor ficticio de primeira ordem. */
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

  /* Nao acumula a integral quando a saida esta saturada, como no ATmega. */
  if ((saida >= 255.0f && erro > 0.0f) || (saida <= 0.0f && erro < 0.0f)) {
    integral -= erro * DT;
  }
  rpm += (saida * 200.0f / 255.0f - rpm) * DT / 0.5f;
}

void publicarTelemetria() {
  for (int i = 0; i < 4; i++) {
    simularPasso();
  }

  presenca = 0;
  if (rpm > 5.0f && millis() - ultimaPeca >= PERIODO_PECA_MS) {
    ultimaPeca = millis();
    presenca = 1;
    pecas++;
  }

  /* Ruido de ate 1 RPM, para parecer uma leitura de sensor. */
  float rpmLido = rpm > 1.0f ? rpm + random(-100, 101) / 100.0f : 0.0f;

  char mensagem[256];
  snprintf(mensagem, sizeof(mensagem),
           "{\"presenca\":%d,\"rpm\":%.3f,\"setpoint\":%.3f,\"erro\":%.3f,"
           "\"p\":%.3f,\"i\":%.3f,\"d\":%.3f,"
           "\"kp\":%.3f,\"ki\":%.3f,\"kd\":%.3f,\"pecas\":%u}",
           presenca, rpmLido, setpoint, erro, termoP, termoI, termoD,
           kp, ki, kd, pecas);

  bool ok = mqtt.publish(MQTT_TOPICO_TELEMETRIA, mensagem);

  if (!ok || millis() - ultimoLog >= PERIODO_LOG_MS) {
    ultimoLog = millis();
    Serial.printf("%s %s\n", ok ? "Publicado:" : "FALHA ao publicar:", mensagem);
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n\n=== Teste MQTT da esteira: dados FALSOS ===");

  conectarWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(aoReceberMqtt);
  mqtt.setBufferSize(512);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  unsigned long agora = millis();
  if (!mqtt.connected()) {
    if (ultimaReconexao == 0 || agora - ultimaReconexao >= PERIODO_RECONEXAO_MS) {
      ultimaReconexao = agora;
      conectarMqtt();
    }
    return;
  }

  mqtt.loop();
  if (agora - ultimaTelemetria >= PERIODO_TELEMETRIA_MS) {
    ultimaTelemetria = agora;
    publicarTelemetria();
  }
}
