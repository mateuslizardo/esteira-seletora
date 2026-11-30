#ifndef CONFIG_H
#define CONFIG_H

#define WIFI_SSID "SUA_REDE_WIFI"
#define WIFI_SENHA "SUA_SENHA_WIFI"

#define MQTT_HOST "broker.exemplo.com"
#define MQTT_PORT 1883
#define MQTT_USUARIO ""
#define MQTT_SENHA ""
#define MQTT_CLIENT_ID "esteira-esp8266"

#define MQTT_TOPICO_TELEMETRIA "esteira/telemetria"
#define MQTT_TOPICO_AJUSTE "esteira/ajuste"

/* GPIO14 (D5) recebe do TX do ATmega; GPIO12 (D6) transmite para o RX dele. */
#define UART_RX_PIN 14
#define UART_TX_PIN 12
#define UART_BAUD 9600

#endif
