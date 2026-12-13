#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <SoftwareSerial.h>

#include "config.h"
#include "uart_link.h"

SoftwareSerial AtmegaSerial(UART_RX_PIN, UART_TX_PIN);
WiFiClient wifiCliente;
PubSubClient mqtt(wifiCliente);
Telemetria telemetria;

unsigned long ultimoReconexao = 0;

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);

  Serial.println("Conectando ao Wi-Fi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  Serial.print("Wi-Fi conectado: ");
  Serial.println(WiFi.localIP());
}

void aoReceberMqtt(char *topico, byte *dados, unsigned int tamanho) {
  // Apenas o topico de ajuste altera o PID do ATmega.
  if (strcmp(topico, MQTT_TOPICO_AJUSTE) != 0) {
    return;
  }

  String mensagem;
  for (unsigned int i = 0; i < tamanho; i++) {
    mensagem += (char)dados[i];
  }

  StaticJsonDocument<128> ajuste;
  DeserializationError erro = deserializeJson(ajuste, mensagem);

  if (erro) {
    Serial.println("Mensagem MQTT de ajuste invalida");
    return;
  }

  float kp = ajuste["kp"] | telemetria.kp;
  float ki = ajuste["ki"] | telemetria.ki;
  float kd = ajuste["kd"] | telemetria.kd;
  float setpoint = ajuste["setpoint"] | telemetria.setpoint;

  // Mantem compatibilidade com os ajustes de PID e encaminha tambem a velocidade desejada.
  AtmegaSerial.print("SET,");
  AtmegaSerial.print(kp, 3);
  AtmegaSerial.print(',');
  AtmegaSerial.print(ki, 3);
  AtmegaSerial.print(',');
  AtmegaSerial.print(kd, 3);
  AtmegaSerial.print(',');
  AtmegaSerial.println(setpoint, 3);
  Serial.printf("Ajuste enviado ao ATmega: kp=%.3f ki=%.3f kd=%.3f setpoint=%.3f\n",
                kp, ki, kd, setpoint);
}

void conectarMqtt() {
  if (mqtt.connected()) {
    return;
  }

  Serial.print("Conectando ao MQTT...");

  bool conectado;
  if (strlen(MQTT_USUARIO) > 0) {
    conectado = mqtt.connect(MQTT_CLIENT_ID, MQTT_USUARIO, MQTT_SENHA);
  } else {
    conectado = mqtt.connect(MQTT_CLIENT_ID);
  }

  if (conectado) {
    mqtt.subscribe(MQTT_TOPICO_AJUSTE, 1);
    Serial.println(" conectado");
  } else {
    Serial.print(" falhou, rc=");
    Serial.println(mqtt.state());
  }
}

void publicarTelemetria() {
  // Converte a estrutura recebida pela UART para o JSON publicado no MQTT.
  StaticJsonDocument<512> json;
  json["presenca"] = telemetria.presenca;
  json["rpm"] = telemetria.rpm;
  json["setpoint"] = telemetria.setpoint;
  json["erro"] = telemetria.erro;
  json["p"] = telemetria.p;
  json["i"] = telemetria.i;
  json["d"] = telemetria.d;
  json["kp"] = telemetria.kp;
  json["ki"] = telemetria.ki;
  json["kd"] = telemetria.kd;
  json["pecas"] = telemetria.pecas;

  String mensagem;
  serializeJson(json, mensagem);

  mqtt.publish(MQTT_TOPICO_TELEMETRIA, mensagem.c_str(), true);
}

void setup() {
  Serial.begin(115200);
  AtmegaSerial.begin(UART_BAUD);
  AtmegaSerial.setTimeout(100);

  memset(&telemetria, 0, sizeof(telemetria));

  conectarWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(aoReceberMqtt);
  conectarMqtt();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  if (!mqtt.connected()) {
    unsigned long agora = millis();
    if (agora - ultimoReconexao >= 3000) {
      ultimoReconexao = agora;
      conectarMqtt();
    }
  } else {
    mqtt.loop();
  }

  // Cada linha valida recebida do ATmega atualiza a ultima telemetria publicada.
  if (AtmegaSerial.available()) {
    String linha = AtmegaSerial.readStringUntil('\n');
    if (uart_parse_telemetria(linha, telemetria)) {
      if (mqtt.connected()) {
        publicarTelemetria();
      }
    }
  }
}
